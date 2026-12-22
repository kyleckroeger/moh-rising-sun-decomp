// AI-assisted reconstruction of the GR8E69 VMBase hardware interface.
// See docs/research/library-restoration.md.
#include "vm_private.h"

extern u32 g_originalSR7;
extern u32 g_originalSDR1;
extern BOOL g_baseInitialized;
void __VMBASESetupSDR1(u32 msr, u32 sdr1, u32 scratch);

void __VMBASERestoreVMRegisters(void) {
    if (g_baseInitialized == TRUE) {
        register u32 segment = g_originalSR7;
        register u32 msr;
        u32 sdr1;

        asm { mtsr 7, segment }
        sdr1 = g_originalSDR1;
        asm { mfmsr msr }
        msr &= ~0x30;
        __VMBASESetupSDR1(msr, sdr1, 0);
    }
}
