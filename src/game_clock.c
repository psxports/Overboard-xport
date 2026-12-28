#include "game_clock.h"
#include "heap_blocks.h"
#include "scene_matrices.h"
#include "xport.h"
#include "sprite_packets.h"
#include "psx.h"
#include "native_runtime.h"
#include "native_timers.h"
#include "world_grid.h"
#include "native_heap.h"
#include "collision_slots.h"
#include "frame.h"
#include "session.h"
#include "sound.h"
#include "native_cd_toc.h"
#include "background.h"
#include "archive_files.h"
#include "loading.h"

uint32 fps_previous_ms;
uint32 simulation_ms;
uint32 event_time_ms;
uint32 replay_playing;
static uint32 timer_interval_ticks;
uint32 countdown_centiseconds;

GAME_CLOCK game_clock;
static uint32 last_read_ms;

void game_clock_reset(void)
{
    FUNCTION_MARKER(0x80054CA8, "SLES_008.65");
    game_clock.elapsed_ticks = 0;
    game_clock.elapsed_ms = 0;
    last_read_ms = 0;
    timer_interval_ticks = 0;
}

uint32 game_clock_read(void)
{
    FUNCTION_MARKER(0x80054C14, "SLES_008.65");
    uint32 counter = 0;
    if (game_clock.elapsed_ms)
    {
        counter = native_timers_get(0xF2000001);
        native_pump();
    }
    uint32 now = game_clock.elapsed_ms + (sint32)(1000 * counter) / GAME_TICKS_PER_SECOND;
    if (now > last_read_ms)
        last_read_ms = now;
    return last_read_ms;
}

sint32 game_clock_pause(void)
{
    FUNCTION_MARKER(0x80054CD8, "SLES_008.65");
    game_clock.paused = 1;
    return 1;
}

void game_clock_resume(void)
{
    FUNCTION_MARKER(0x80054CEC, "SLES_008.65");
    game_clock.paused = 0;
}

static GAME_TIMER *timer_head;
static GAME_TIMER countdown_timer;
static uint32 timer_users;
static sint32 timer_event;

static sint32 timer_interrupt(void)
{
    FUNCTION_MARKER(0x80054780, "SLES_008.65");
    native_timers_stop(0xF2000001);
    native_pump();
    uint32 previous_interval = timer_interval_ticks;
    if (!game_clock.paused)
    {
        game_clock.elapsed_ticks += previous_interval;
        game_clock.elapsed_ms += 1000 * previous_interval / GAME_TICKS_PER_SECOND;
    }

    uint32 interval = 0x10000;
    for (GAME_TIMER *timer = timer_head; timer; timer = timer->next)
    {
        timer->remaining -= previous_interval;
        if ((sint32)timer->remaining <= 0)
        {
            timer->remaining += timer->period;
            ++timer->pending;
        }
        if (timer->remaining < interval && (sint32)timer->remaining > 0)
            interval = timer->remaining;
    }
    if (interval >= 30000)
        interval = 30000;
    timer_interval_ticks = interval;
    GAME_TIMER *timer = timer_head;
    while (timer)
    {
        GAME_TIMER *next = timer->next;
        if (timer->pending)
        {
            timer->callback();
            native_pump();
        }
        timer = next;
    }
    native_timers_set(0xF2000001, interval, 4096);
    native_pump();
    native_timers_start(0xF2000001);
    native_pump();
    sint32 result = EnableEvent(timer_event);
    native_pump();
    return result;
}

sint32 timers_start(void)
{
    FUNCTION_MARKER(0x8005491C, "SLES_008.65");
    if (++timer_users != 1u)
        return (sint32)timer_users;
    timer_interval_ticks = 0;
    timer_head = NULL;
    game_clock.elapsed_ticks = 0;
    game_clock.elapsed_ms = 0;
    sint32 event = OpenEvent(0xF2000001, 2, 4096, timer_interrupt);
    native_pump();
    timer_event = event;
    native_timers_set(0xF2000001, 2880, 4096);
    native_pump();
    native_timers_start(0xF2000001);
    native_pump();
    game_clock.paused = 0;
    sint32 result = EnableEvent(timer_event);
    native_pump();
    return result;
}

uint32 timers_stop(void)
{
    FUNCTION_MARKER(0x800549D4, "SLES_008.65");
    if (--timer_users)
        return timer_users;
    CloseEvent(timer_event);
    uint32 result = native_timers_stop(0xF2000001);
    native_pump();
    return result;
}

void timer_register(GAME_TIMER *timer, void (*callback)(void), uint32 hz)
{
    FUNCTION_MARKER(0x80054A24, "SLES_008.65");
    if (!hz)
        native_guest_break(0x80054A24, 7);
    for (GAME_TIMER *active = timer_head; active; active = active->next)
    {
        if (active == timer)
            native_missing(0x80054A24, 0, 1);
    }
    timer->pending = 0;
    timer->callback = callback;
    timer->next = timer_head;
    timer->period = GAME_TICKS_PER_SECOND / hz;
    timer->remaining = timer_interval_ticks + timer->period;
    enter_timer_critical_section();
    timer_head = timer;
    leave_timer_critical_section();
}

void timer_remove(GAME_TIMER *timer)
{
    FUNCTION_MARKER(0x80054B68, "SLES_008.65");
    GAME_TIMER **link = &timer_head;
    while (*link && *link != timer)
    {
        link = &(*link)->next;
    }
    if (*link)
    {
        enter_timer_critical_section();
        *link = timer->next;
        timer->next = NULL;
        leave_timer_critical_section();
    }
}

static void countdown_tick(void)
{
    FUNCTION_MARKER(0x80054AE0, "SLES_008.65");
    if ((sint32)countdown_centiseconds > 0)
        --countdown_centiseconds;
    countdown_timer.pending = 0;
}

void countdown_start(void)
{
    FUNCTION_MARKER(0x80054B30, "SLES_008.65");
    countdown_centiseconds = 0;
    timer_register(&countdown_timer, countdown_tick, 100);
}

void leave_timer_critical_section(void)
{
    FUNCTION_MARKER(0x800558F4, "SLES_008.65");
    xport_bios_exit_critical();
    native_timers_critical(1);
}

void enter_timer_critical_section(void)
{
    FUNCTION_MARKER(0x800558E4, "SLES_008.65");
    native_timers_critical(0);
    xport_bios_enter_critical();
}
