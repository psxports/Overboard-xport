#include <stdlib.h>

#include "native_runtime.h"
#include "heap_blocks.h"
#include "psx.h"
#include "psx_spu.h"
#include "scene_matrices.h"
#include "xport.h"
#include "sprite_packets.h"
#include "native_heap.h"
#include "native_timers.h"
#include "native_cd_toc.h"
#include "psx_gpu.h"

static uint32 cd_read_events_enabled;
static uint32 native_cd_read_pending;

static void native_cd_sync_event(uint8 status, uint8 *result)
{
    DeliverEvent(0xF0000003, 0x20);
}

static void native_cd_ready_event(uint8 status, uint8 *result)
{
    if (status == CdlDataEnd && music.state == 1)
    {
        music.ended = 1;
    }
    DeliverEvent(0xF0000003, 0x40);
}

const uint32 xport_cd_ready_callback_address = 0;
const uint32 xport_cd_sync_callback_address = 0;
const uint32 xport_cd_status_address = 0;
const uint32 xport_cd_setloc_table_address = 0;

uint32 cd_init(void)
{
    uint32 ready = 0;
    if (CdInit())
    {
        CdSyncCallback(native_cd_sync_event);
        CdReadyCallback(native_cd_ready_event);
        cd_read_events_enabled = 1;
        native_cd_read_pending = 0;
        ready = CD_cw(1, NULL, NULL, 0) == 0;
    }
    native_pump();
    return ready;
}

sint32 cd_completion(void)
{
    sint32 status = CD_sync(0, NULL);
    native_pump();
    return status;
}

sint32 cd_read_sectors(uint32 sectors, uint32 *destination)
{
    CdRead((sint32)sectors, destination, 128);
    native_cd_read_pending = 1;
    native_pump();
    for (;;)
    {
        sint32 result = CdReadSync(1, NULL);
        if (native_cd_read_pending && result <= 0)
        {
            native_cd_read_pending = 0;
            if (cd_read_events_enabled)
                DeliverEvent(0xF0000003, 0x40);
        }
        native_pump();
        if (result <= 0)
            return result;
        VSync(0);
        native_pump();
    }
}

__declspec(noreturn) void native_missing(uint32 target, uint32 expected, uint32 supplied)
{
    char message[256];
    FILE *log;
    snprintf(message, sizeof(message), "Unimplemented native call %08X (expected args %u, supplied %u)", target, expected, supplied);
    log = xport_fopen("../status/native-repair/last-error.log", "w");
    if (log)
    {
        fputs(message, log);
        fputc('\n', log);
        fclose(log);
    }
    fprintf(stderr, "%s\n", message);
    xport_message_error("Overboard! startup failure", message);
    exit(1);
}

uint32 native_missing_value(uint32 owner, const char *carrier)
{
    fprintf(stderr, "Missing carrier %s in guest function %08X\n", carrier, owner);
    native_missing(owner, UINT32_MAX, UINT32_MAX);
}

void native_guest_break(uint32 owner, uint32 code)
{
    char message[128];
    sprintf(message, "Original MIPS BREAK %u in function %08X", code, owner);
    xport_message_error("Overboard! original exception", message);
    exit(1);
}

void native_runtime_init(void)
{
    native_timers_init();
}

void native_pump(void)
{
    static uint32 running;
    if (running || native_timers_dispatching())
        return;
    running = 1;
    native_timers_poll();
    if (VSync(-1) < 0)
        native_missing(0x80059CA8, 1, 0);
    /* Native VSync polling owns field presentation */
    running = 0;
}
