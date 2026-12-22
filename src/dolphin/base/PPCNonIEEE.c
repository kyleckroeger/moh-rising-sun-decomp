// AI-assisted selection from dolsdk2004 src/base/PPCArch.c. See docs/Dolphin.md.
#include <dolphin.h>
#include <dolphin/base/PPCArch.h>

asm void PPCSetFpNonIEEEMode() {
	nofralloc
	mtfsb1 29
	blr
}
