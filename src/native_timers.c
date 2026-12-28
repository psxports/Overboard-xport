#include "native_timers.h"
#include "native_runtime.h"
#include "psx.h"

/* PAL GPU clock divided by the 3406 clocks in each scanline */
#define PAL_GPU_HZ 53203425ull
#define PAL_LINE_US_DENOM 3406000000ull
static uint64 timer_time;
static uint64 timer_fraction;
static uint32 timer_configured;
static uint32 timer_irq_enabled;
static uint32 timer_pending;
static uint32 timer_interrupts_enabled = 1;
static uint32 timer_delivering;

void native_timers_init(void)
{
    psx_root_counter_bind(0, 0);
    psx_native_irq_spu_bus_bind();
    timer_time = xport_timer_get();
    timer_fraction = 0;
    timer_configured = 0;
    timer_irq_enabled = 0;
    timer_pending = 0;
    timer_interrupts_enabled = 1;
    timer_delivering = 0;
}

static void timer_advance_to(uint64 now)
{
    uint64 elapsed;
    uint64 scaled;
    uint64 ticks;
    uint64 value;
    uint32 period;
    PsxTimerState state;
    if (now < timer_time)
        native_missing(0x80055984, 0, 1);
    elapsed = now - timer_time;
    timer_time = now;
    if (!timer_configured)
        return;
    scaled = (elapsed % PAL_LINE_US_DENOM) * PAL_GPU_HZ + timer_fraction;
    ticks = (elapsed / PAL_LINE_US_DENOM) * PAL_GPU_HZ + scaled / PAL_LINE_US_DENOM;
    timer_fraction = scaled % PAL_LINE_US_DENOM;
    if (!ticks)
        return;
    psx_timers_export(&state);
    period = state.target[1] ? state.target[1] : 0x10000;
    value = state.counter[1] + ticks;
    if (value >= period)
    {
        state.mode[1] |= 0x800;
        /* The hardware IRQ latch coalesces elapsed targets until delivery */
        if (state.mode[1] & 0x10)
            timer_pending = 1;
    }
    state.counter[1] = (uint32)(value % period);
    if (!psx_timers_import(&state))
        native_missing(0x80055984, 1, 0);
}

void native_timers_poll(void)
{
    uint64 now;
    if (timer_delivering)
        return;
    now = xport_timer_get();
    for (;;)
    {
        uint64 next = now;
        PsxTimerState state;
        if (timer_pending && timer_irq_enabled && timer_interrupts_enabled)
        {
            timer_pending = 0;
            timer_delivering = 1;
            /* Reprogram the counter at its IRQ time, before catching up further */
            DeliverEvent(0xF2000001, 2);
            timer_delivering = 0;
        }
        if (timer_time >= now)
            return;
        psx_timers_export(&state);
        if (timer_configured && timer_irq_enabled && timer_interrupts_enabled && state.mode[1] & 0x10)
        {
            uint32 period = state.target[1] ? state.target[1] : 0x10000;
            uint64 remaining = period - state.counter[1] % period;
            uint64 delay = (remaining * PAL_LINE_US_DENOM - timer_fraction + PAL_GPU_HZ - 1) / PAL_GPU_HZ;
            if (delay < now - timer_time)
                next = timer_time + delay;
        }
        /* Enabled interrupts run between targets even when presentation stalled */
        timer_advance_to(next);
    }
}

void native_timers_critical(uint32 enabled)
{
    timer_interrupts_enabled = enabled != 0;
    if (enabled)
        native_timers_poll();
}

uint32 native_timers_dispatching(void)
{
    return timer_delivering;
}

uint32 native_timers_set(uint32 counter, uint32 target, uint32 mode)
{
    uint32 index = (uint16)counter;
    uint32 result;
    native_timers_poll();
    if (index >= 3)
        return 0;
    /* TODO Support CPU-clock counters and synchronized gate modes when reached */
    if (index != 1 || mode & 0x11 || mode & ~0x1011)
        native_missing(0x80055984, 0x1000, mode);
    result = SetRCnt(index, (uint16)target, mode);
    timer_configured = result;
    if (!timer_delivering)
        timer_time = xport_timer_get();
    timer_pending = 0;
    return result;
}

uint32 native_timers_get(uint32 counter)
{
    PsxTimerState state;
    uint32 index = (uint16)counter;
    native_timers_poll();
    if (index >= 3)
        return 0;
    if (index != 1)
        native_missing(0x80055A24, 1, index);
    psx_timers_export(&state);
    return state.counter[index];
}

uint32 native_timers_start(uint32 counter)
{
    StartRCnt(counter);
    uint32 index = (uint16)counter;
    native_timers_poll();
    if (index >= 3)
        return 0;
    if (index != 1)
        native_missing(0x80055A5C, 1, index);
    timer_irq_enabled = 1;
    return 1;
}

uint32 native_timers_stop(uint32 counter)
{
    psx_root_counter_stop(counter);
    uint32 index = (uint16)counter;
    native_timers_poll();
    if (index >= 3)
        return 1;
    if (index != 1)
        native_missing(0x80055A90, 1, index);
    /* StopRCnt masks interrupts while the hardware counter keeps counting */
    timer_irq_enabled = 0;
    return 1;
}
