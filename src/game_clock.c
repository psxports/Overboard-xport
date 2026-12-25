#include "draft_signatures.h"
#include "game_clock.h"
#include "native_runtime.h"
#include "native_timers.h"
#include "psx.h"

uint32 fps_previous_ms;
uint32 simulation_ms;
uint32 event_time_ms;
uint32 replay_playing;
uint32 replay_recording;
static uint32 timer_interval_ticks;
uint32 countdown_centiseconds;

GAME_CLOCK game_clock;
static uint32 last_read_ms;

void game_clock_reset(void)
{
    FUNCTION_MARKER(0x80054CA8u, "SLES_008.65");
    w_u32(0x800896BCu, 0u);
    game_clock.elapsed_ticks = 0;
    game_clock.elapsed_ms = 0;
    last_read_ms = 0;
    timer_interval_ticks = 0;
}

uint32 game_clock_read(void)
{
    FUNCTION_MARKER(0x80054C14u, "SLES_008.65");
    uint32 counter = 0;
    if (game_clock.elapsed_ms)
    {
        counter = ob_native_timers_get(0xF2000001u);
        ob_native_pump();
    }
    uint32 now = game_clock.elapsed_ms + (uint32)((sint32)(1000u * counter) / GAME_TICKS_PER_SECOND);
    if (now > last_read_ms)
        last_read_ms = now;
    return last_read_ms;
}

sint32 game_clock_pause(void)
{
    FUNCTION_MARKER(0x80054CD8u, "SLES_008.65");
    game_clock.paused = 1;
    return 1;
}

void game_clock_resume(void)
{
    FUNCTION_MARKER(0x80054CECu, "SLES_008.65");
    game_clock.paused = 0;
}

static GAME_TIMER *timer_head;
static GAME_TIMER countdown_timer;
static uint32 timer_users;
static sint32 timer_event;

static sint32 timer_interrupt(void)
{
    FUNCTION_MARKER(0x80054780u, "SLES_008.65");
    ob_native_timers_stop(0xF2000001u);
    ob_native_pump();
    uint32 previous_interval = timer_interval_ticks;
    if (!game_clock.paused)
    {
        game_clock.elapsed_ticks += previous_interval;
        game_clock.elapsed_ms += (1000u * previous_interval) / GAME_TICKS_PER_SECOND;
    }

    uint32 interval = 0x10000u;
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
    if (interval >= 30000u)
        interval = 30000u;
    timer_interval_ticks = interval;
    GAME_TIMER *timer = timer_head;
    while (timer)
    {
        GAME_TIMER *next = timer->next;
        if (timer->pending)
        {
            timer->callback();
            ob_native_pump();
        }
        timer = next;
    }
    ob_native_timers_set(0xF2000001u, interval, 4096u);
    ob_native_pump();
    ob_native_timers_start(0xF2000001u);
    ob_native_pump();
    sint32 result = EnableEvent(timer_event);
    ob_native_pump();
    return result;
}

sint32 timers_start(void)
{
    FUNCTION_MARKER(0x8005491Cu, "SLES_008.65");
    if (++timer_users != 1u)
        return (sint32)timer_users;
    timer_interval_ticks = 0;
    timer_head = NULL;
    w_u32(0x800896BCu, 0u);
    game_clock.elapsed_ticks = 0;
    game_clock.elapsed_ms = 0;
    sint32 event = OpenEvent(0xF2000001u, 2, 4096, timer_interrupt);
    ob_native_pump();
    timer_event = event;
    ob_native_timers_set(0xF2000001u, 2880u, 4096u);
    ob_native_pump();
    ob_native_timers_start(0xF2000001u);
    ob_native_pump();
    game_clock.paused = 0;
    sint32 result = EnableEvent(timer_event);
    ob_native_pump();
    return result;
}

uint32 timers_stop(void)
{
    FUNCTION_MARKER(0x800549D4u, "SLES_008.65");
    if (--timer_users)
        return timer_users;
    CloseEvent(timer_event);
    uint32 result = ob_native_timers_stop(0xF2000001u);
    ob_native_pump();
    return result;
}

void timer_register(GAME_TIMER *timer, void (*callback)(void), uint32 hz)
{
    FUNCTION_MARKER(0x80054A24u, "SLES_008.65");
    if (!hz)
        ob_native_guest_break(0x80054A24u, 7);
    for (GAME_TIMER *active = timer_head; active; active = active->next)
    {
        if (active == timer)
            ob_native_missing(0x80054A24u, 0, 1);
    }
    timer->pending = 0;
    timer->callback = callback;
    timer->next = timer_head;
    timer->period = GAME_TICKS_PER_SECOND / hz;
    timer->remaining = timer_interval_ticks + timer->period;
    sub_800558E4();
    timer_head = timer;
    sub_800558F4();
}

void timer_remove(GAME_TIMER *timer)
{
    FUNCTION_MARKER(0x80054B68u, "SLES_008.65");
    GAME_TIMER **link = &timer_head;
    while (*link && *link != timer)
    {
        link = &(*link)->next;
    }
    if (*link)
    {
        sub_800558E4();
        *link = timer->next;
        timer->next = NULL;
        sub_800558F4();
    }
}

static void countdown_tick(void)
{
    FUNCTION_MARKER(0x80054AE0u, "SLES_008.65");
    if ((sint32)countdown_centiseconds > 0)
        --countdown_centiseconds;
    countdown_timer.pending = 0;
}

void countdown_start(void)
{
    FUNCTION_MARKER(0x80054B30u, "SLES_008.65");
    countdown_centiseconds = 0;
    timer_register(&countdown_timer, countdown_tick, 100u);
}
