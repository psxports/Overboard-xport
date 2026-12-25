#include "sound.h"
#include "draft_signatures.h"
#include "native_runtime.h"
#include "native_cd_toc.h"
#include "psx.h"
#include "psx_spu.h"
#include <stdio.h>
#include <string.h>

static uint8 toc_bcd(uint32 value)
{
    return (uint8)(((value / 10u) << 4) | (value % 10u));
}

static sint32 toc_position(CdlLOC *position, uint32 frame)
{
    uint32 minute = frame / 4500u;
    if (minute > 99u)
        return 0;
    position->minute = toc_bcd(minute);
    position->second = toc_bcd((frame / 75u) % 60u);
    position->sector = toc_bcd(frame % 75u);
    position->track = 0;
    return 1;
}

typedef struct OB_DATA_FILE
{
    const char *path;
    uint32 sector;
    uint32 size;
    uint32 sector_bytes;
    uint32 offset;
} OB_DATA_FILE;

#include "native_cd_files.inc"

static FILE *data_stream;
static const OB_DATA_FILE *data_file;

static void data_close(void *context)
{

    if (data_stream) fclose(data_stream);
    data_stream = NULL;
    data_file = NULL;
}

static sint32 data_open(const OB_DATA_FILE *file)
{
    char path[256];
    if (data_file == file && data_stream) return 1;
    data_close(NULL);
    snprintf(path, sizeof(path), "DATA/%s", file->path);
    data_stream = xport_fopen(path, "rb");
    if (!data_stream) return 0;
    data_file = file;
    return 1;
}

static CdlFILE *data_search(void *context, CdlFILE *result, const char *path)
{
    char name[256];
    size_t length = 0;
    const char *leaf = path;

    while (*path == '/' || *path == '\\') ++path;
    leaf = path;
    while (*path && *path != ';')
    {
        char c = *path++;
        if (length + 1u >= sizeof(name)) return NULL;
        if (c == '\\' || c == '/') { c = '/'; leaf = path; }
        if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
        name[length++] = c;
    }
    if (*path && strcmp(path, ";1") != 0) return NULL;
    name[length] = 0;
    for (size_t i = 0; i < sizeof(ob_data_files) / sizeof(ob_data_files[0]); ++i)
    {
        const OB_DATA_FILE *file = &ob_data_files[i];
        if (strcmp(name, file->path) != 0) continue;
        if (!data_open(file)) return NULL;
        memset(result, 0, sizeof(*result));
        CdIntToPos((sint32)file->sector, &result->pos);
        result->size = file->size;
        snprintf(result->name, sizeof(result->name), "%s", leaf);
        return result;
    }
    return NULL;
}

static sint32 data_read(void *context, uint32 sector, uint8 buffer[2352], uint32 *sector_bytes)
{

    for (size_t i = 0; i < sizeof(ob_data_files) / sizeof(ob_data_files[0]); ++i)
    {
        const OB_DATA_FILE *file = &ob_data_files[i];
        uint32 relative, bytes;
        if (sector < file->sector) continue;
        relative = sector - file->sector;
        if (relative >= (file->size + 2047u) / 2048u) continue;
        if (!data_open(file)) return 0;
        if (fseek(data_stream, (long)(file->offset + relative * file->sector_bytes), SEEK_SET) != 0) return 0;
        bytes = file->sector_bytes;
        if (bytes == 2048u && file->size - relative * 2048u < bytes)
            bytes = file->size - relative * 2048u;
        memset(buffer, 0, 2352u);
        if (xport_fread(buffer + (file->sector_bytes == 2048u ? 24u : 0u), 1u, bytes, data_stream) != bytes) return 0;
        *sector_bytes = file->sector_bytes;
        return 1;
    }
    /* The transport prefetches past file boundaries before Pause completes */
    memset(buffer, 0, 2352u);
    *sector_bytes = 2048u;
    return 1;
}

sint32 ob_native_cd_files_init(void)
{
    const XPORT_CD_SOURCE source = {NULL, 49988u, data_read, data_search, data_close};
    return xport_cd_mount_source(&source);
}

sint32 ob_native_cd_toc_init(void)
{
    CdlLOC toc[100] = {0};
    for (uint32 i = 0; i < sizeof(ob_track_frames) / sizeof(ob_track_frames[0]); ++i)
        if (!toc_position(&toc[i], ob_track_frames[i])) return 0;
    return CdSetToc(toc, 31);
}

static sint32 audio_track;

sint32 ob_native_cd_audio_track(void)
{
    /* Track identity follows the successful native WAV open */
    /* TODO Observe completion and absolute CD playback position when available */
    return audio_track;
}

MUSIC_PLAYBACK music;

sint32 music_read_toc(void)
{
    CdlLOC toc[100];
    sint32 tracks = CdGetToc(toc);
    if (tracks > 0)
    {
        for (sint32 i = 0; i <= tracks; ++i)
        {
            music.positions[i].minute = toc[i].minute;
            music.positions[i].second = toc[i].second;
            music.positions[i].sector = 0;
        }
    }
    ob_native_pump();
    music.tracks = tracks;
    return tracks;
}

uint32 cd_command(uint8 command, void *parameter, sint32 blocking)
{
    static sint32 pending_track;
    uint32 result;
    if (command == 2u)
    {
        CdlLOC toc[100];
        sint32 tracks = CdGetToc(toc);
        pending_track = 0;
        if (parameter && tracks == 31)
        {
            const CdlLOC *position = parameter;
            for (sint32 track = 2; track <= tracks; ++track)
            {
                if (position->minute == toc[track].minute && position->second == toc[track].second &&
                    (position->sector == 0 || position->sector == toc[track].sector))
                {
                    pending_track = track;
                    ob_native_pump();
                    return 1;
                }
            }
        }
    }
    else if (command == CdlPlay && !parameter && pending_track)
    {
        sint32 track = pending_track;
        result = (uint32)CdPlay(1, &track, 0);
        if (result)
            audio_track = track;
        ob_native_pump();
        return result;
    }
    else if (command == CdlStop)
    {
        pending_track = 0;
        audio_track = 0;
    }
    if (blocking)
        result = (uint32)CdControlB(command, parameter, NULL);
    else
        result = CD_cw(command, parameter, NULL, 0u) == 0;
    ob_native_pump();
    return result;
}

sint32 music_init(void)
{
    FUNCTION_MARKER(0x8001F874u, "SLES_008.65");
    sint32 result = sound_settings.enabled;
    if (result != 0)
    {
        cd_init();
        uint8 mode = 5;
        while (cd_command(CdlSetmode, &mode, 1) != 1)
        {
        }
        while (music_read_toc() < 0)
        {
        }
        music.enabled = 1;
        SpuCommonAttr attr = {0};
        attr.mask = 960;
        attr.cd.mix = 1;
        music.flags = 0;
        music.repeat = 0;
        attr.cd.reverb = 0;
        attr.cd.volume.left = 0x7FFF;
        attr.cd.volume.right = 0x7FFF;
        SpuSetCommonAttr(&attr);
        ob_native_pump();
        result = sound_settings.reverb_reserved;
        if (result != 0)
        {
            result = SpuSetReverb(1);
            ob_native_pump();
        }
    }
    return result;
}

sint32 music_play(sint32 track, sint32 repeat)
{
    FUNCTION_MARKER(0x8001F9B0u, "SLES_008.65");
    if (!music.enabled)
        return 0;
    music_set_volume(127u);
    if (track > music.tracks)
        return 1;
    if (track <= 0)
        return 5;
    uint8 mode = 5;
    while (cd_command(CdlSetmode, &mode, 0) != 1)
    {
    }
    while (cd_command(2, &music.positions[track], 1) != 1)
    {
    }
    while (cd_command(CdlPlay, NULL, 1) != 1)
    {
    }
    music.repeat = (uint8)repeat;
    music.selected = track;
    music.state = 1;
    music.flags |= 2u;
    return music.flags;
}

uint32 music_update(void)
{
    FUNCTION_MARKER(0x8001fc60u, "SLES_008.65");
    if (!music.enabled)
        return 0;
    sint32 track = ob_native_cd_audio_track();
    if (track <= 0 || track > 99)
        ob_native_missing(0x8001FC60u, 1u, (uint32)track);
    if (music.selected >= track)
    {
        music.flags |= 2u;
        return music.flags;
    }
    if ((music.flags & 3u) == 3u)
    {
        music.flags &= 0xFDu;
        ob_draft_unresolved_call(r_u32(0x80084A4C), 0u);
    }
    if (!music.repeat)
        music_set_volume(0);
    while (cd_command(2, &music.positions[music.selected], 0) != 1)
    {
    }
    while (cd_command(CdlPlay, NULL, 0) != 1)
    {
    }
    return 1;
}

uint32 music_pause_or_stop(void)
{
    FUNCTION_MARKER(0x8001FAC8, "SLES_008.65");
    uint32 result = music.enabled;
    if (result)
    {
        uint32 command = music.state == 1 ? 9 : 8;
        while (cd_command(command, NULL, 1) != 1)
        {
        }
        result = 2;
        music.state = (uint8)(result);
    }
    return result;
}

uint32 music_pause(void)
{
    FUNCTION_MARKER(0x8001FB50, "SLES_008.65");
    uint32 result = music.enabled;
    if (result)
    {
        result = music.state;
        if (result)
        {
            result = music.state;
            if (result == 1)
            {
                while (cd_command(CdlPause, NULL, 1) != 1)
                {
                }
                result = 2;
                music.state = (uint8)(result);
            }
        }
    }
    return result;
}

uint32 music_resume(void)
{
    FUNCTION_MARKER(0x8001FBCC, "SLES_008.65");
    uint32 result = music.enabled;
    if (result)
    {
        result = music.state;
        if (result == 2)
        {
            while (cd_command(CdlPlay, NULL, 1) != 1)
            {
            }
            result = 1;
            music.state = (uint8)(result);
        }
    }
    return result;
}
