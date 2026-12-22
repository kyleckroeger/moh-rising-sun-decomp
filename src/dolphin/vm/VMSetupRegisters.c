// AI-assisted reconstruction of the GR8E69 VMBase hardware interface.
// See docs/research/library-restoration.md.
#include "vm_private.h"

extern u32 g_originalSR7;
extern u32 g_originalSDR1;
extern VMPageEntry *g_vmBasePageTable;
void __VMBASESetupSDR1(u32 msr, u32 sdr1, u32 scratch);

void __VMBASESetupVMRegisters(void) {
    register u32 segment;
    register u32 zero = 0;
    register u32 msr;
    register u32 sdr1;
    u32 table;
    u32 mask;

    asm { mfsr segment, 7 }
    asm { mtsr 7, zero }
    g_originalSR7 = segment;
    asm { mfmsr msr }
    asm { mfsdr1 sdr1 }
    g_originalSDR1 = sdr1;
    mask = sdr1 & 0xffff;
    table = (u32)g_vmBasePageTable & 0x7fff0000;
    sdr1 = mask + table;
    __VMBASESetupSDR1(msr & ~0x30, sdr1, 0);
}
