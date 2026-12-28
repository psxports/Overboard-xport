#ifndef GAME_CLOCK_H
#define GAME_CLOCK_H

#include "xport.h"

enum
{
    GAME_TICKS_PER_SECOND = 14400
};

extern uint32 fps_previous_ms;
extern uint32 simulation_ms;
extern uint32 event_time_ms;
extern uint32 replay_playing;

typedef struct GAME_TIMER
{
    struct GAME_TIMER *next;
    void (*callback)(void);
    uint32 period;
    uint32 remaining;
    uint32 pending;
} GAME_TIMER;

sint32 timers_start(void);
uint32 timers_stop(void);
void timer_register(GAME_TIMER *timer, void (*callback)(void), uint32 hz);
void timer_remove(GAME_TIMER *timer);

extern uint32 countdown_centiseconds;

typedef struct
{
    uint32 elapsed_ticks;
    uint32 elapsed_ms;
    uint32 paused;
} GAME_CLOCK;

extern GAME_CLOCK game_clock;

void game_clock_seed(void);
uint32 game_clock_pending(void);
uint32 game_clock_step(void);
int game_clock_changed(uint32 epoch);
float game_clock_phase(void);
void game_clock_reset(void);
uint32 game_clock_read(void);
sint32 game_clock_pause(void);
void game_clock_resume(void);
void countdown_start(void);

void leave_timer_critical_section(void);
void enter_timer_critical_section(void);

#endif
