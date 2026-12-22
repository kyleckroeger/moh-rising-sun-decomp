// AI-assisted reconstruction of the two VM exception vectors from GR8E69.
// The context save adapts the Dolphin OS exception vector. See src/dolphin/NOTICE
// and docs/research/library-restoration.md for provenance and entry conventions.
#include "vm_private.h"
#include <dolphin/base/PPCArch.h>
#include <dolphin/os/OSException.h>

#define CURRENT_CONTEXT_PHYSICAL 0xc0
#define CURRENT_CONTEXT_VIRTUAL 0xd4

// Before translation is enabled, preserve the interrupted GPRs and CR in SPRGs.
#define RESTORE_FAULT_STATE() \
    mfsprg r4, 3;             \
    mtcr r4;                  \
    mfsprg r4, 0;             \
    mfsprg r5, 1;             \
    mfsprg r6, 2

static asm void VM_HANDLER(void) {
    nofralloc

    mtsprg  0, r4
    mtsprg  1, r5
    mtsprg  2, r6
    mfcr    r4
    mtsprg  3, r4

    // A missing translation in [0x7e000000, 0x80000000) belongs to VM.
    READ_FAULT_ADDRESS r5
    li      r6, 0x7e
    slwi    r6, r6, 24
    cmplw   r5, r6
    blt     chain
    READ_FAULT_ADDRESS r5
    li      r6, 0x80
    slwi    r6, r6, 24
    cmplw   r5, r6
    bge     chain
    READ_FAULT_STATUS r5
    rlwinm  r6, r5, 0, 1, 1
    cmplwi  r6, 0
    beq     chain
    RESTORE_FAULT_STATE()

    // Save the volatile part of the context before switching to virtual addresses.
    mtsprg  0, r4
    lwz     r4, CURRENT_CONTEXT_PHYSICAL
    stw     r3, OS_CONTEXT_R3(r4)
    mfsprg  r3, 0
    stw     r3, OS_CONTEXT_R4(r4)
    stw     r5, OS_CONTEXT_R5(r4)
    lhz     r3, OS_CONTEXT_STATE(r4)
    ori     r3, r3, OS_CONTEXT_STATE_EXC
    sth     r3, OS_CONTEXT_STATE(r4)
    mfcr    r3
    stw     r3, OS_CONTEXT_CR(r4)
    mflr    r3
    stw     r3, OS_CONTEXT_LR(r4)
    mfctr   r3
    stw     r3, OS_CONTEXT_CTR(r4)
    mfxer   r3
    stw     r3, OS_CONTEXT_XER(r4)
    mfsrr0  r3
    stw     r3, OS_CONTEXT_SRR0(r4)
    mfsrr1  r3
    stw     r3, OS_CONTEXT_SRR1(r4)
    mr      r5, r3

    mfmsr   r3
    ori     r3, r3, 0x30
    mtsrr1  r3
    lwz     r3, CURRENT_CONTEXT_VIRTUAL
    lis     r5, VM_PREPARE@ha
    addi    r5, r5, VM_PREPARE@l
    mtsrr0  r5
    rfi

chain:
    RESTORE_FAULT_STATE()
    // VM setup fills these two slots with the displaced instruction and branch back.
entry VM_ORIGINAL
    nop
entry VM_BRANCH_BACK
    nop
}
