// AI-assisted adaptation of Frontline v1.0, dolphin/os/OSMemory.c.
// Attribution and GR8E69 changes in docs/research/frontline-library.md.
#include <dolphin.h>
#include <dolphin/os.h>
#include "__os.h"

// File-local callbacks and hardware routines in OSMemory.c.
extern void RealMode(u32);
extern void Config24MB(void);
extern void Config48MB(void);
extern void MEMIntrruptHandler(__OSInterrupt, OSContext*);
extern OSResetFunctionInfo ResetFunctionInfo;

inline u32 OSGetPhysicalMemSize(void) { return __OSPhysicalMemSize; }
inline u32 OSGetConsoleSimulatedMemSize(void) { return __OSSimulatedMemSize; }

void __OSInitMemoryProtection(void) {
#ifndef DEBUG
    // Inherited from the Frontline reconstruction. The original locals are unknown.
    u32 padding[9];
    u32 temp;
#endif
    u32 size;
    BOOL enabled;

    size = OSGetConsoleSimulatedMemSize();
    enabled = OSDisableInterrupts();

    __MEMRegs[16] = 0;
    __MEMRegs[8] = 0xFF;

    __OSMaskInterrupts(OS_INTERRUPTMASK_MEM_0 | OS_INTERRUPTMASK_MEM_1 | OS_INTERRUPTMASK_MEM_2 |
                       OS_INTERRUPTMASK_MEM_3);
    __OSSetInterruptHandler(__OS_INTERRUPT_MEM_0, MEMIntrruptHandler);
    __OSSetInterruptHandler(__OS_INTERRUPT_MEM_1, MEMIntrruptHandler);
    __OSSetInterruptHandler(__OS_INTERRUPT_MEM_2, MEMIntrruptHandler);
    __OSSetInterruptHandler(__OS_INTERRUPT_MEM_3, MEMIntrruptHandler);
    __OSSetInterruptHandler(__OS_INTERRUPT_MEM_ADDRESS, MEMIntrruptHandler);
    OSRegisterResetFunction(&ResetFunctionInfo);

#ifdef DEBUG
    if (__OSSimulatedMemSize < __OSPhysicalMemSize && __OSSimulatedMemSize == 0x1800000)
#else
    temp = OSGetConsoleSimulatedMemSize();  // not sure how else to get the order right on retail
    if (temp < OSGetPhysicalMemSize() && temp == 0x1800000)
#endif
    {
        DCInvalidateRange((void*)0x81800000, 0x1800000);
        __MEMRegs[20] = 2;
    }

    if (size <= 0x1800000) {
        RealMode((u32)&Config24MB);
    } else if (size <= 0x3000000) {
        RealMode((u32)&Config48MB);
    }

    __OSUnmaskInterrupts(OS_INTERRUPTMASK_MEM_ADDRESS);
    OSRestoreInterrupts(enabled);
}
