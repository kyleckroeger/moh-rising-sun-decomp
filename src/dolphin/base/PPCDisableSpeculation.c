// AI-assisted adaptation of dolsdk2004 PPCArch.c. See docs/Dolphin.md.
#include <dolphin/types.h>
#include <dolphin/base/PPCArch.h>

void PPCDisableSpeculation(void) {
    PPCMthid0(PPCMfhid0() | HID0_SPD);
}
