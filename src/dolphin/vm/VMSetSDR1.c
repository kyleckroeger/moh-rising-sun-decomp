// AI-assisted reconstruction of the GR8E69 VMBase hardware interface.
// See docs/research/library-restoration.md.
#include "vm_private.h"

void __VMBASESetupVMRegisters_SetSDR1(void);
void __VMBASESetupVMRegisters_End(void);

// The page table switch runs with instruction and data translation off.
// Each rfi continues at a named entry in the same function, preserving LR.
static asm void __VMBASESetupSDR1(register u32 msr, register u32 sdr1, register u32 next) {
    nofralloc
    mtsrr1  msr
    lis     next, __VMBASESetupVMRegisters_SetSDR1@ha
    addi    next, next, __VMBASESetupVMRegisters_SetSDR1@l
    clrlwi  next, next, 1
    mtsrr0  next
    rfi

entry __VMBASESetupVMRegisters_SetSDR1
    sync
    mtsdr1  sdr1
    sync
    mfmsr   msr
    ori     msr, msr, 0x30
    mtsrr1  msr
    lis     next, __VMBASESetupVMRegisters_End@ha
    addi    next, next, __VMBASESetupVMRegisters_End@l
    mtsrr0  next
    rfi

entry __VMBASESetupVMRegisters_End
    nop
    blr
}
