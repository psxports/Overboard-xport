#ifndef RESULTS_H
#define RESULTS_H

#include "xport.h"

typedef enum
{
    ROUND_PLAYING,
    ROUND_TIME_UP,
    ROUND_SHOW_RESULTS,
    ROUND_FINISHED,
    ROUND_SHOW_WINNER,
    ROUND_CLEAR_WINNER,
    ROUND_SHOW_RANKS
} ROUND_PHASE;

typedef struct
{
    ROUND_PHASE phase;
    uint32 round_start;
    uint32 fade_time_ms;
    uint32 frame_count;
    uint8 fade_intensity;
    uint32 level_complete;
    uint32 game_over;
    uint8 protected_players;
} ROUND_STATE;

extern ROUND_STATE round_state;
uint32 player_defeated(uint32 object, uint32 time);
sint32 round_transition(void);
void results_update(uint32 time);

#endif
