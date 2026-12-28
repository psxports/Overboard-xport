#ifndef NATIVE_CD_TOC_H
#define NATIVE_CD_TOC_H
#include "psx.h"

typedef struct
{
    CdlLOC positions[100];
    sint32 tracks;
    sint32 selected;
    uint32 level_track;
    uint32 requested_track;
    uint32 previous_track;
    uint8 enabled;
    uint8 flags;
    uint8 repeat;
    uint8 ended;
    uint8 state;
} MUSIC_PLAYBACK;

extern MUSIC_PLAYBACK music;
sint32 music_read_toc(void);
void cd_position(sint32 frame, CdlLOC *position);
uint32 cd_init(void);
sint32 cd_completion(void);
sint32 cd_read_sectors(uint32 sectors, uint32 *destination);
sint32 native_cd_files_init(void);
sint32 native_cd_toc_init(void);
uint32 cd_command(uint8 command, void *parameter, sint32 blocking);
sint32 music_init(void);
sint32 music_play(sint32 track, sint32 repeat);
uint32 music_update(void);
uint32 music_pause_or_stop(void);
uint32 music_pause(void);
uint32 music_resume(void);
#endif
