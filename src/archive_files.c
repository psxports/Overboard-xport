#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "archive_files.h"
#include "xport_trace.h"
#include "native_heap.h"
#include "game_clock.h"
#include "heap_blocks.h"
#include "loading.h"
#include "scene_matrices.h"
#include "xport.h"
#include "sprite_packets.h"
#include "psx.h"
#include "native_cd_toc.h"
#include "native_runtime.h"
#include "world_grid.h"
#include "collision_slots.h"
#include "frame.h"
#include "session.h"
#include "sound.h"
#include "native_timers.h"
#include "background.h"
#include "actors.h"
#include "fixed_angles.h"
#include "game_camera.h"
#include "scene_events.h"
#include "psx_gpu.h"
#include "texture.h"
#include "actor_slots.h"
#include "results.h"
#include "controls.h"

typedef struct
{
    uint32 open, position, frame, size;
} ARCHIVE_FILE;

typedef struct
{
    char path[20];
    uint32 frame, size;
} FILE_LOCATION;

static ARCHIVE_FILE files[3];
static FILE_LOCATION locations[10];
static uint32 next_location;
static uint32 sector_reads, fills;
static uint32 block_sectors = 128;
static uint32 block_valid, block_number, block_age;
static uint32 *sector_cache;

uint32 archive_reset(void)
{
    FUNCTION_MARKER(0x80054CFC, "SLES_008.65");
    for (uint32 i = 0; i < 3; ++i)
    {
        files[i].open = 0;
    }
    next_location = 0;
    for (uint32 i = 0; i < 10; ++i)
    {
        locations[i].path[0] = 0;
    }
    fills = sector_reads = 0;
    return 0;
}

static uint32 archive_frame(CdlLOC position)
{
    FUNCTION_MARKER(0x80054D50, "SLES_008.65");
    return 4500 * (10 * (position.minute >> 4) + (position.minute & 15)) + 75 * (10 * (position.second >> 4) + (position.second & 15)) + (10 * (position.sector >> 4) + (position.sector & 15));
}

static uint32 archive_open(char *name)
{
    FUNCTION_MARKER(0x80054EFC, "SLES_008.65");
    if (*name == '_')
        ++name;
    for (size_t i = 0;; ++i)
    {
        size_t length = strlen(name);
        native_pump();
        if (i >= length)
            break;
        if (name[i] >= 'a' && name[i] <= 'z')
            name[i] -= 32;
    }
    uint32 index = 0;
    while (index < 3 && files[index].open)
    {
        ++index;
    }
    if (index == 3)
        return UINT32_MAX;

    FILE_LOCATION location = {0};
    uint32 length = 0;
    if (*name != '\\')
        location.path[length++] = '\\';
    for (char ch = *name; ch; ch = *++name)
    {
        if (length >= sizeof(location.path) - 3)
            return UINT32_MAX;
        location.path[length++] = (char)ch;
    }
    native_pump();
    memcpy(location.path + length, ";1", 3);
    native_pump();

    uint32 match = 0;
    for (; match < 10; ++match)
    {
        sint32 equal = strcmp(locations[match].path, location.path) == 0;
        native_pump();
        if (equal)
            break;
    }
    if (match < 10)
    {
        location.frame = locations[match].frame;
        location.size = locations[match].size;
    }
    else
    {
        CdlFILE entry;
        uint32 attempts = 0;
        for (;;)
        {
            CdlFILE *found = CdSearchFile(&entry, location.path);
            native_pump();
            if (found)
                break;
            if (++attempts == 1000)
                return UINT32_MAX;
        }
        location.frame = archive_frame(entry.pos);
        location.size = entry.size;
    }
    files[index].open = 1;
    files[index].position = 0;
    files[index].frame = location.frame;
    files[index].size = location.size;
    memcpy(locations[next_location].path, location.path, sizeof(location.path));
    native_pump();
    locations[next_location].frame = location.frame;
    locations[next_location].size = location.size;
    next_location = (next_location + 1) % 10;
    return index;
}

static uint32 archive_close(uint32 index)
{
    FUNCTION_MARKER(0x800551B0, "SLES_008.65");
    if (index >= 3)
        return UINT32_MAX;
    files[index].open = 0;
    return 0;
}

static uint32 archive_seek(uint32 index, uint32 offset, uint32 origin)
{
    FUNCTION_MARKER(0x800551F8, "SLES_008.65");
    if (index >= 3 || !files[index].open)
        return UINT32_MAX;
    ARCHIVE_FILE *file = &files[index];
    if (origin == 0)
        file->position = offset;
    else if (origin == 1)
        file->position += offset;
    else if (origin == 2)
        file->position = file->size + offset;
    return file->position;
}

static uint32 archive_size(uint32 index)
{
    FUNCTION_MARKER(0x800556D8, "SLES_008.65");
    XASSERT(index < 3);
    return index < 3 ? files[index].size : 0;
}

static uint32 archive_read_sectors(uint32 frame, uint32 *destination, uint32 sectors)
{
    FUNCTION_MARKER(0x800552D4, "SLES_008.65");
    CdlLOC position = {0};
    sint32 cd_sync_event, cd_error_event;
    ++sector_reads;
    cd_position((sint32)frame, &position);
    cd_sync_event = OpenEvent(0xF0000003, 32, 0x2000, NULL);
    native_pump();
    cd_error_event = OpenEvent(0xF0000003, 0x8000, 0x2000, NULL);
    native_pump();
    EnableEvent(cd_sync_event);
    native_pump();
    EnableEvent(cd_error_event);
    native_pump();
    cd_command(2, &position, 0);
    CloseEvent(cd_sync_event);
    native_pump();
    CloseEvent(cd_error_event);
    native_pump();
    return cd_read_sectors(sectors, destination);
}

static uint32 archive_read(void *destination, uint32 bytes, uint32 index)
{
    FUNCTION_MARKER(0x800553D0, "SLES_008.65");
    XASSERT(index < 3);
    if (index >= 3)
        return 0;
    ARCHIVE_FILE *file = &files[index];
    uint32 position = file->position;
    if (!destination || !sector_cache || position >= file->size)
        return 0;
    if (bytes > file->size - position)
        bytes = file->size - position;
    if (!bytes)
        return 0;
    if (!block_sectors)
        xport_mips_break(7);
    uint32 first = ((position >> 11) + file->frame) / block_sectors;
    uint32 offset = position + (file->frame << 11) - ((first * block_sectors) << 11);
    uint32 remaining = bytes;
    sint32 count = (((position + bytes - 1) >> 11) + file->frame) / block_sectors - first + 1;
    for (sint32 i = 0; i < count; ++i)
    {
        uint32 block = first + i;
        if (!block_valid || block_number != block)
        {
            archive_read_sectors(block * block_sectors, sector_cache, block_sectors);
            block_number = block;
            block_valid = 1;
            block_age = fills++;
        }
        uint32 capacity = block_sectors << 11;
        uint32 chunk = capacity - offset < remaining ? capacity - offset : remaining;
        memcpy(destination, (const uint8 *)sector_cache + offset, chunk);
        native_pump();
        remaining -= chunk;
        if (!remaining)
            break;
        destination = (uint8 *)destination + chunk;
        offset = 0;
    }
    file->position += bytes;
    return bytes;
}

void archive_cache_release(void)
{
    FUNCTION_MARKER(0x80055808, "SLES_008.65");
    block_valid = 0;
    free(sector_cache);
    sector_cache = NULL;
    native_pump();
    native_pump();
}

uint32 archive_cache_allocate(uint32 kib)
{
    FUNCTION_MARKER(0x8005577C, "SLES_008.65");
    block_sectors = (uint16)kib >> 1;
    block_valid = 0;
    free(sector_cache);
    sector_cache = calloc(block_sectors, 2048);
    if (!sector_cache)
        abort();
    return 1;
}

uint32 archive_cache_default(void)
{
    FUNCTION_MARKER(0x800556F4, "SLES_008.65");
    return archive_cache_allocate(256);
}

static sint32 archive_count;
static uint32 archive_indices[31];

uint32 read_resource_block(RESOURCE_SLOT *handle)
{
    FUNCTION_MARKER(0x80025ABC, "SLES_008.65");
    uint32 key = handle->tag;
    uint32 offset = (key & ~63u) >> 4;
    uint32 selector = key >> 2 & 15;
    /* selector zero originally reads the adjacent frame timestamp */
    uint32 file = selector ? archive_indices[selector - 1] : fps_previous_ms;

    struct
    {
        uint32 key, size, unused;
        uint16 flags, type;
        uint32 references;
    } header;

    uint32 offsets[32];
    uint32 error = 300;
    if (archive_seek(file, offset, 0) != offset)
        goto done;
    error = 301;
    if (archive_read(&header, sizeof(header), file) != 20)
        goto done;
    error = 302;
    if (header.key != key)
        goto done;

    uint32 size = header.size;
    allocate_heap_resource(handle, size, 7);
    error = 303;
    if (!handle->block)
        goto done;
    uint8 *payload = malloc(size ? size : 1);
    handle->block->data = payload;
    if (!payload)
    {
        xport_message_error("Overboard!", "Cannot allocate resource data");
        exit(1);
    }
    if (size && archive_read(payload, size, file) != size)
        goto done;
    if (load_progress_callback)
    {
        load_progress_callback(size);
        native_pump();
    }

    uint32 remaining = header.references;
    while (remaining)
    {
        uint32 count = remaining > 32 ? 32 : remaining;
        remaining -= count;
        error = 304;
        if (archive_read(offsets, count * 4, file) != count * 4)
            goto done;
        for (uint32 i = 0; i < count; ++i)
        {
            uint32 field = offsets[i];
            error = 305;
            if (size < 4 || field > size - 4)
                goto done;
            uint16 id;
            memcpy(&id, payload + field, sizeof(id));
            error = 306;
            if (!resource_slot(id))
                goto done;
        }
    }
    assign_resource_type(handle, header.type);
    error = 0;
done:
    return error;
}

static sint32 read_archive_file(uint8 **data, char *path)
{
    FUNCTION_MARKER(0x80025CB4, "SLES_008.65");
    uint32 file = archive_open(path);
    if (file == UINT32_MAX)
        return 0;
    uint32 length = archive_size(file);
    *data = malloc(length);
    uint32 received = archive_read(*data, length, file);
    archive_close(file);
    return received == length ? (sint32)received : 0;
}

static uint32 directory_signature_matches(const uint8 *data, const char *signature)
{
    FUNCTION_MARKER(0x80025D6C, "SLES_008.65");
    return memcmp(data, signature, 8) == 0 ? UINT32_MAX : 0;
}

sint32 open_resource_directory(void)
{
    FUNCTION_MARKER(0x80024F24, "SLES_008.65");
    char path[] = "RES.RDR";
    uint8 *directory = NULL;
    sint32 error = 100;
    sint32 length = read_archive_file(&directory, path);
    if (length < 12)
        goto done;
    uint32 valid = directory_signature_matches(directory, "RDR2   ");
    native_pump();
    if (!valid)
        goto done;
    memcpy(&archive_count, directory + 8, sizeof(archive_count));
    error = 101;
    if (archive_count >= 32 || archive_count > (length - 12) / 64)
        goto done;
    for (sint32 i = 0; i < archive_count; ++i)
    {
        char name[65];
        memcpy(name, directory + 12 + 64 * i, 64);
        name[64] = 0;
        uint32 file = archive_open(name);
        archive_indices[i] = file;
        error = 102;
        if ((sint32)file < 0)
            goto done;
    }
    free(directory);
    directory = NULL;
    native_pump();
    native_pump();
    memcpy(path, "RES.RDA", sizeof(path));
    error = 200;
    length = read_archive_file(&directory, path);
    if (length < 16)
        goto done;
    valid = directory_signature_matches(directory, "RDA2   ");
    native_pump();
    if (!valid)
        goto done;
    uint32 count;
    memcpy(&count, directory + 8, sizeof(count));
    uint16 resource_directory_count = (uint16)count;
    if (resource_directory_count > (length - 16) / 4)
        goto done;
    for (uint32 id = 1; id < resource_directory_count; ++id)
    {
        error = 201;
        if (!reserve_handle(id))
            goto done;
        uint32 entry;
        memcpy(&entry, directory + 16 + 4 * id, sizeof(entry));
        if (entry == 257)
            create_resource_type(id);
        else
        {
            RESOURCE_SLOT *slot = resource_slot(id);
            native_pump();
            slot->tag = entry;
        }
    }
    free(directory);
    directory = NULL;
    native_pump();
    native_pump();
    native_pump();
    register_resource_load(RESOURCE_LIST, load_resource_list);
    native_pump();
    error = 0;
done:
    free(directory);
    return error;
}

uint32 install_resource_directory(uint16 identifier)
{
    FUNCTION_MARKER(0x800251E8, "SLES_008.65");
    RESOURCE_SLOT *handle = resource_slot(identifier);
    ensure_resource_loaded(handle);
    memory_lock_handle(handle, 1);
    const uint32 *directory = (const uint32 *)handle->block->data;
    uint32 bytes = directory[3];
    for (sint32 i = 1; i < (sint32)directory[2]; ++i)
    {
        uint32 key = directory[4 + i];
        if (key == 1)
            continue;
        RESOURCE_SLOT *slot = resource_slot((uint16)i);
        if (slot->block)
            release_heap_resource(slot);
        slot->tag = key;
    }
    memory_unlock_handle(handle, 1);
    release_heap_resource(handle);
    return bytes;
}

RESOURCE_SLOT *texture_resource_slot(uint32 identifier)
{
    FUNCTION_MARKER(0x80025874, "SLES_008.65");
    return resource_slot(identifier & 0xFFFF);
}

uint32 swap_bytes(uint32 value)
{
    FUNCTION_MARKER(0x80020260, "SLES_008.65");
    return value >> 24 | value >> 8 & 0xFF00 | (value & 0xFF00) << 8 | value << 24;
}

static uint32 load_resource_block(RESOURCE_SLOT *handle)
{
    FUNCTION_MARKER(0x80025A9C, "SLES_008.65");
    return read_resource_block(handle);
}

RESOURCE_SLOT *acquire_resource(RESOURCE_SLOT *handle)
{
    FUNCTION_MARKER(0x800257CC, "SLES_008.65");
    if (!handle->block && (handle->tag & 3) == 1)
        load_resource_block(handle);
    if (handle->block)
        ++handle->block->references;
    return handle;
}

RESOURCE_SLOT *acquire_resource_by_id(uint32 identifier)
{
    FUNCTION_MARKER(0x80025700, "SLES_008.65");
    return acquire_resource(resource_slot(identifier));
}

uint32 discard_resource(RESOURCE_SLOT *handle)
{
    FUNCTION_MARKER(0x800259AC, "SLES_008.65");
    if (handle->block)
        return release_heap_resource(handle);
    return handle->tag & 3;
}

sint32 ensure_resource_loaded(RESOURCE_SLOT *handle)
{
    FUNCTION_MARKER(0x800256CC, "SLES_008.65");
    if (handle->block)
        return 0;
    uint32 flags = handle->tag & 3;
    if (flags == 1)
        return (sint32)load_resource_block(handle);
    return flags;
}

uint32 load_resource_list(RESOURCE_SLOT *handle)
{
    FUNCTION_MARKER(0x8002512c, "SLES_008.65");
    memory_lock_handle(handle, 1);
    native_pump();
    uint32 count = memory_payload_size(handle) / 2;
    native_pump();
    const uint16 *ids = (const uint16 *)handle->block->data;
    for (uint32 i = 0; i < count; ++i)
    {
        RESOURCE_SLOT *slot = resource_slot(ids[i]);
        native_pump();
        if (slot->block || slot->tag != 1)
            ensure_resource_loaded(slot);
    }
    memory_unlock_handle(handle, 1);
    native_pump();
    release_heap_resource(handle);
    handle->tag = 1;
    return 1;
}

void cd_position(sint32 frame, CdlLOC *position)
{
    FUNCTION_MARKER(0x80054E08, "SLES_008.65");
    sint32 minutes = frame / 4500;
    sint32 seconds = frame / 75 - 60 * minutes;
    sint32 sectors = frame % 75;
    position->minute = (uint8)(minutes % 10 + 16 * (minutes / 10));
    position->second = (uint8)(seconds % 10 + 16 * (seconds / 10));
    position->sector = (uint8)(sectors % 10 + 16 * (sectors / 10));
}
