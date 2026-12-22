// AI-assisted selection from dolsdk2004 src/os/__ppc_eabi_init.c. See docs/Dolphin.md.
#include <dolphin.h>
#include <dolphin/os.h>

extern void __OSPSInit(void);
extern void __OSFPRInit(void);
extern void __OSCacheInit(void);
__declspec(section ".init") asm void __init_hardware(void);

__declspec(section ".init") asm void __init_hardware(void)
{ // clang-format off
    nofralloc
    mfmsr r0
    ori  r0,r0,MSR_FP
    mtmsr r0
    mflr    r31
    bl      __OSPSInit
    bl      __OSFPRInit
    bl      __OSCacheInit
    mtlr    r31
    blr
}
