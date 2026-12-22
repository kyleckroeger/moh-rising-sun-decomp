// AI-assisted selection from dolsdk2004 src/os/OSInterrupt.c. See docs/Dolphin.md.
#include <dolphin.h>
#include <dolphin/os.h>
#include "os/__os.h"

static asm void ExternalInterruptHandler(register __OSException exception,
                                         register OSContext* context) {
#pragma unused(exception)
    nofralloc
    OS_EXCEPTION_SAVE_GPRS(context)

    stwu r1, -0x8(r1)
    b __OSDispatchInterrupt
}
