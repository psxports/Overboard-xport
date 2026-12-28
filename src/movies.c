#include <string.h>
#include "movies.h"
#include "native_heap.h"
#include "frame.h"
#include "sound.h"
#include "scene_matrices.h"
#include "psx.h"
#include "heap_blocks.h"
#include "xport.h"
#include "sprite_packets.h"
#include "native_runtime.h"
#include "native_cd_toc.h"
#include "controls.h"

static void movie_play(const char *path)
{
    FUNCTION_MARKER(0x8008D0D8, "MOVIE.BIN");
    // the 240 pixel logo uses a 256 pixel scanout on both display pages
    static const XportFmvPresentation logo = {.width = 256, .height = 240, .video_x = 8, .controllers = 1, .skip_buttons = PADstart | PADRdown};
    sint32 result = !strcmp(path, "DATA/FMV/LOGO.STR") ? xport_fmv_play_presented(path, 0, 0, &logo) : xport_fmv_play(path);
    sint32 mounted = native_cd_files_init();
    snapshot_controller_flags();
    if (!mounted || result < 0)
        xport_message_error("Overboard!", "Cannot play fullscreen movie or restore DATA access");
    native_pump();
}

uint32 movie_play_startup(void)
{
    FUNCTION_MARKER(0x80023C08, "SLES_008.65");
    scene_reset_lights(0, 0, 0);
    scene_add_light(menu_light, 255, 2, 255, 255, 255);
    cd_init();
    start_configured_sound();
    music_init();
    native_pump();
#if defined(AP_WEB)
    movie_play("DATA/FMV/INTRO.STR");
#else
    static const char *const startup_movies[] = {"DATA/FMV/PSYGLOGO.STR", "DATA/FMV/LOGO.STR", "DATA/FMV/DOLBY.STR", "DATA/FMV/INTRO.STR"};
    for (uint32 i = 0; i < 4; ++i)
    {
        movie_play(startup_movies[i]);
        if (i == 3)
            break;
        uint32 skip = consume_button_edge(3);
        native_pump();
        if (skip)
            break;
    }
#endif
    fade_music_volume(0x3FFFF);
    clear_video_memory();
    music_init();
    return purge_unlocked_blocks();
}

static uint32 movie_play_ending(const char *path)
{
    cd_init();
    start_configured_sound();
    music_init();
    native_pump();
    movie_play(path);
    clear_video_memory();
    music_init();
    return purge_unlocked_blocks();
}

uint32 movie_play_defeat(void)
{
    FUNCTION_MARKER(0x80023D40, "SLES_008.65");
    return movie_play_ending("DATA/FMV/LOSE.STR");
}

uint32 movie_play_victory(void)
{
    FUNCTION_MARKER(0x80023DB8, "SLES_008.65");
    return movie_play_ending("DATA/FMV/WIN.STR");
}
