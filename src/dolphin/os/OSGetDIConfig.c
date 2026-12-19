// AI-assisted adaptation of Frontline v1.0, dolsdk2001/os/OS.c.
// Attribution and GR8E69 changes in docs/research/frontline-library.md.
#include <dolphin.h>
#include <dolphin/os.h>
#include "__os.h"

u32 __OSGetDIConfig(void) {
    return (u8)__DIRegs[9];
}
