// AI-assisted selection from dolsdk2004 src/os/OSSync.c. See docs/Dolphin.md.
#include <dolphin.h>
#include <dolphin/os.h>
#include "os/__os.h"

void __OSSystemCallVectorStart(void);
void __OSSystemCallVectorEnd(void);

static asm void SystemCallVector(void) {
entry __OSSystemCallVectorStart
    nofralloc
    mfspr r9, HID0
    ori r10, r9, 0x8
    mtspr HID0, r10
    isync
    sync
    mtspr HID0, r9
    rfi
entry __OSSystemCallVectorEnd
    nop
}
