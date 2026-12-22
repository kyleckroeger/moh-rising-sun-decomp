// AI-assisted selection from dolsdk2004 src/os/OSAlarm.c. See docs/Dolphin.md.
#include <dolphin.h>
#include <dolphin/os.h>
#include "os/__os.h"

extern void DecrementerExceptionCallback(__OSException, OSContext*);

static asm void DecrementerExceptionHandler(register __OSException exception,
                                            register OSContext* context) {
    nofralloc
    OS_EXCEPTION_SAVE_GPRS(context)
    stwu r1, -8(r1)
    b DecrementerExceptionCallback
}
