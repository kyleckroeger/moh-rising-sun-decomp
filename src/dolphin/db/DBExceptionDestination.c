// AI-assisted selection from dolsdk2004 src/db/db.c. See docs/Dolphin.md.
#include <dolphin/base/PPCArch.h>
#include <dolphin/db.h>
#include <dolphin/os.h>

extern void __DBExceptionDestinationAux(void);

asm void __DBExceptionDestination(void) {
    nofralloc
    mfmsr r3
    ori r3, r3, 0x30
    mtmsr r3
    b __DBExceptionDestinationAux
}
