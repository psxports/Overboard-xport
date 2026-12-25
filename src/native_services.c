#include "native_services.h"
#include "native_runtime.h"
#include "psx.h"
#include "psx_spu.h"
#include <stdio.h>
#include <stdlib.h>

static uint32 ob_format_console(uint32 count, const uint32 *args, sint32 font)
{
    uint32 buffer = ob_draft_scratch_acquire(4096);
    uint32 arguments[17];
    arguments[0] = buffer;
    for (uint32 i = 0; i < count; ++i) arguments[i + 1] = args[i];
    uint32 length = ob_native_sprintf(count + 1, arguments);
    const char *message = (const char *)psx_addr(buffer, length + 1);
    uint32 result;
    if (font) result = (uint32)FntPrint("%s", message);
    else { fputs(message, stdout); result = length; }
    ob_draft_scratch_release(buffer);
    return result;
}

static void service_arguments(uint32 target, uint32 count, uint32 required)
{
    if (count != required)
        ob_native_missing(target, required, count);
}

sint32 ob_native_services_call(uint32 target, uint32 count, const uint32 *args, uint32 *result)
{
    switch (target)
    {
        case 0x80064018:
        case 0x8005B38C:
            if (!count) ob_native_missing(target, 1, count);
            *result = ob_format_console(count, args, target == 0x8005B38C);
            return 1;
        case 0x80063F28:
            service_arguments(target, count, 1);
            exit((sint32)args[0]);
        case 0x8005FB18:
            service_arguments(target, count, 2);
            InitHeap(args[0], args[1]);
            *result = 0;
            return 1;
        case 0x8005D398:
        {
            service_arguments(target, count, 5);
            void *packet = psx_addr(args[0], 12);
            PSX_RECT *window = args[4] ? (PSX_RECT *)psx_addr(args[4], sizeof(PSX_RECT)) : NULL;
            SetDrawMode(packet, args[1], args[2], (uint16)args[3], window);
            *result = r_u32(args[0] + 8);
            return 1;
        }
        case 0x8005B068:
            service_arguments(target, count, 1);
            /* The diagnostic caller discards the native font packet pointer */
            FntFlush((sint32)args[0]);
            *result = 0;
            return 1;
        case 0x80064028u:
            *result = ob_native_sprintf(count, args);
            return 1;

        case 0x80063FE8u:
            service_arguments(target, count, 0u);
            *result = (uint32)randPSX();
            return 1;
        case 0x80063FF8u:
            service_arguments(target, count, 1u);
            srandPSX(args[0]);
            *result = 0u;
            return 1;
        case 0x80059E8Cu:
            service_arguments(target, count, 1u);
            *result = ChangeClearPAD(args[0]);
            return 1;
        default:
            return 0;
    }
}
