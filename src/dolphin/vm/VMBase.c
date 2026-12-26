// AI-assisted C reconstruction of the GR8E69 virtual memory library and its hardware interface.
// See docs/research/library-restoration.md.
#include "vm_private.h"
#include <dolphin/base/PPCArch.h>
#include <dolphin/os/OSException.h>

static u32 g_originalSDR1;
static u32 g_originalSR7;
static BOOL g_baseInitialized;
static VMSwapCallback cbVMSwapPageIn;
static u8 *g_vmBaseLockedPageTable;
static u32 *g_vmBaseVMReversePageTable;
static VMPageEntry *g_vmBasePageTable;

void VMBASEInit(VMSwapCallback swapIn) {
    if (!g_baseInitialized) {
        BOOL enabled = OSDisableInterrupts();
        u32 gap;

        g_baseInitialized = TRUE;
        __VMBASESetSwapPageCallback(swapIn);

        // Fit the side tables before the next 64 KiB boundary when possible.
        gap = VM_TABLE_SIZE - ((u32)OSGetArenaLo() & (VM_TABLE_SIZE - 1));
        if (gap >= VM_LOCKED_SIZE + VM_REVERSE_SIZE) {
            __VMBASEInitLockedPageTable();
            __VMBASEInitReversePageTable();
            __VMBASEInitPageTable();
        } else if (gap >= VM_REVERSE_SIZE) {
            __VMBASEInitReversePageTable();
            __VMBASEInitPageTable();
            __VMBASEInitLockedPageTable();
        } else if (gap >= VM_LOCKED_SIZE) {
            __VMBASEInitLockedPageTable();
            __VMBASEInitPageTable();
            __VMBASEInitReversePageTable();
        } else {
            __VMBASEInitPageTable();
            __VMBASEInitLockedPageTable();
            __VMBASEInitReversePageTable();
        }
        __VMBASESetupExceptionHandlers();
        __VMBASESetupVMRegisters();
        __VMBASEInvalidateEntireTLB();
        OSRestoreInterrupts(enabled);
    }
}

void VMBASEQuit(void) {
    BOOL enabled = OSDisableInterrupts();
    __VMBASERestoreExceptionHandlers();
    __VMBASERestoreVMRegisters();
    __VMBASEInvalidateEntireTLB();
    g_vmBasePageTable = NULL;
    g_vmBaseVMReversePageTable = NULL;
    g_vmBaseLockedPageTable = NULL;
    cbVMSwapPageIn = NULL;
    g_baseInitialized = FALSE;
    OSRestoreInterrupts(enabled);
}

void VMBASESetPageTableEntry(u32 address, u32 memory, u32 page) {
    VMPageEntry *entry = __VMBASEVirtualAddrToPageTableAddr(address);
    u32 tag = (address & 0x0fc00000) >> 22;
    u32 physical = memory & VM_PTE_PHYSICAL;
    tag |= VM_PTE_VALID;
    entry->tag = tag;
    entry->mapping = physical;
    DCStoreRange(entry, sizeof(*entry));
    __VMBASESetVirtualAddressForPageInMRAM(page, address);
}

void VMBASEClearPageTableEntry(u32 address, u32 page) {
    VMPageEntry *entry = __VMBASEVirtualAddrToPageTableAddr(address);
    entry->tag = 0;
    entry->mapping = 0;
    DCStoreRange(entry, sizeof(*entry));
    __VMBASESetVirtualAddressForPageInMRAM(page, 0);
    VMBASESetPageLocked(page, FALSE);
    __VMBASEClearPageFromTLB(address);
}

BOOL VMBASEIsPageValid(u32 address) {
    return (__VMBASEVirtualAddrToPageTableAddr(address)->tag & VM_PTE_VALID) != 0;
}

BOOL VMBASEIsPageReferenced(u32 address) {
    return (__VMBASEVirtualAddrToPageTableAddr(address)->mapping & VM_PTE_REFERENCED) != 0;
}

BOOL VMBASEIsPageDirty(u32 address) {
    return (__VMBASEVirtualAddrToPageTableAddr(address)->mapping & VM_PTE_DIRTY) != 0;
}

void VMBASESetPageReferenced(u32 address, BOOL referenced) {
    VMPageEntry *entry = __VMBASEVirtualAddrToPageTableAddr(address);
    if (referenced)
        entry->mapping |= VM_PTE_REFERENCED;
    else
        entry->mapping &= ~VM_PTE_REFERENCED;
}

void __VMBASEClearPageFromTLB(u32 address) {
    // Only the low six bits of the virtual page number select a TLB entry.
    register u32 index = address & (63 * VM_PAGE_SIZE);
    asm { tlbsync }
    asm { tlbie index }
}

u32 VMBASEGetPhysicalAddrInMRAM(u32 address) {
    u32 physical = __VMBASEVirtualAddrToPageTableAddr(address)->mapping & VM_PTE_PHYSICAL;
    return physical + 0x80000000;
}

u32 VMBASEGetVirtualAddrFromPageInMRAM(u32 page) {
    return g_vmBaseVMReversePageTable[page];
}

void __VMBASESetVirtualAddressForPageInMRAM(u32 page, u32 address) {
    g_vmBaseVMReversePageTable[page] = address;
}

BOOL VMBASEIsPageLocked(u32 page) {
    return g_vmBaseLockedPageTable[page];
}

void VMBASESetPageLocked(u32 page, BOOL locked) {
    if (locked)
        g_vmBaseLockedPageTable[page] = TRUE;
    else
        g_vmBaseLockedPageTable[page] = FALSE;
}

void __VMBASESetSwapPageCallback(VMSwapCallback callback) {
    cbVMSwapPageIn = callback;
}

void __VMBASEInitPageTable(void) {
    u32 base = (u32)OSGetArenaLo();
    g_vmBasePageTable = (VMPageEntry *)(base + VM_TABLE_SIZE - (base & (VM_TABLE_SIZE - 1)));
    OSSetArenaLo((u8 *)g_vmBasePageTable + VM_TABLE_SIZE);
    __VMBASEInvalidatePageTable();
}

void __VMBASEInitLockedPageTable(void) {
    g_vmBaseLockedPageTable = OSGetArenaLo();
    OSSetArenaLo(g_vmBaseLockedPageTable + VM_LOCKED_SIZE);
    __VMBASEInvalidateLockedPageTable();
}

void __VMBASEInitReversePageTable(void) {
    g_vmBaseVMReversePageTable = OSGetArenaLo();
    OSSetArenaLo((u8 *)g_vmBaseVMReversePageTable + VM_REVERSE_SIZE);
    __VMBASEInvalidateReversePageTable();
}

void __VMBASEInvalidatePageTable(void) {
    u32 i;
    for (i = 0; i < VM_TABLE_SIZE; i += sizeof(VMPageEntry)) {
        ((VMPageEntry *)((u8 *)g_vmBasePageTable + i))->tag = 0;
        ((VMPageEntry *)((u8 *)g_vmBasePageTable + i))->mapping = 0;
    }
    DCStoreRange(g_vmBasePageTable, VM_TABLE_SIZE);
}

void __VMBASEInvalidateLockedPageTable(void) {
    s32 i;
    for (i = 0; i < VM_LOCKED_SIZE; ++i)
        *(u8 *)((u32)g_vmBaseLockedPageTable + i) = FALSE;
}

void __VMBASEInvalidateReversePageTable(void) {
    u32 i;
    for (i = 0; i < VM_REVERSE_SIZE; i += sizeof(u32))
        *(u32 *)((u8 *)g_vmBaseVMReversePageTable + i) = 0;
}

void VMBASEStoreAllPages(VMSwapCallback swapOut) {
    u32 i;
    for (i = 0; i < VM_TABLE_SIZE / sizeof(VMPageEntry); ++i) {
        VMPageEntry *entry = &g_vmBasePageTable[i];
        if ((entry->tag & VM_PTE_VALID) && (entry->mapping & VM_PTE_DIRTY))
            swapOut(__VMBASEPageTableAddrToVirtualAddr(entry));
    }
}

VMPageEntry *__VMBASEVirtualAddrToPageTableAddr(u32 address) {
    u32 group = (address >> 6) & 0xffc0;
    u32 offset = (address >> 19) & 0x38;
    return (VMPageEntry *)(offset | ((u32)g_vmBasePageTable | group));
}

u32 __VMBASEPageTableAddrToVirtualAddr(VMPageEntry *entry) {
    u32 offset = (u32)entry - (u32)g_vmBasePageTable;
    return 0x7e000000 | ((offset & 0x38) << 19) | ((offset & 0xffc0) << 6);
}

void __VMBASEInvalidateEntireTLB(void) {
    register u32 index = 0;
    u32 i;

    asm { tlbsync }
    for (i = 0; i < 64; ++i) {
        asm { tlbie index }
        index += VM_PAGE_SIZE;
    }
}

static void __VMBASESetupSDR1(u32 msr, u32 sdr1, u32 scratch);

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

#define VM_DSI_VECTOR ((u32 *)0x80000300)
#define VM_ISI_VECTOR ((u32 *)0x80000400)
static void __VMBASEDSIExceptionHandler(void);
static void __VMBASEISIExceptionHandler(void);
extern void __VMBASEDSIExceptionHandler_SetBranchBack(void);
extern void __VMBASEISIExceptionHandler_SetBranchBack(void);
extern void __VMBASEDSIExceptionHandler_SetOriginalInstruction(void);
extern void __VMBASEISIExceptionHandler_SetOriginalInstruction(void);

static inline void InvalidateInstruction(register u32 *address, register u32 offset) {
    __isync();
    asm { icbi address, offset }
}

static inline void StoreInstruction(u32 *address, u32 instruction) {
    *address = instruction;
    DCFlushRangeNoSync(address, sizeof(u32));
    __sync();
    InvalidateInstruction(address, 0);
}

void __VMBASESetupExceptionHandlers(void) {
    u32 previous;
    u32 offset;
    u32 back;
    u32 slot;

    // Save each displaced word and continue from the next word on a non-VM fault.
    previous = *VM_DSI_VECTOR;
    offset = (u32)__VMBASEDSIExceptionHandler - (u32)VM_DSI_VECTOR;
    StoreInstruction(VM_DSI_VECTOR, 0x48000000 | offset);
    slot = (u32)__VMBASEDSIExceptionHandler_SetOriginalInstruction;
    StoreInstruction((u32 *)slot, previous);
    slot = (u32)__VMBASEDSIExceptionHandler_SetBranchBack;
    back = slot - (u32)(VM_DSI_VECTOR + 1);
    StoreInstruction((u32 *)slot, 0x48000000 | (-back & 0x03ffffff));

    previous = *VM_ISI_VECTOR;
    offset = (u32)__VMBASEISIExceptionHandler - (u32)VM_ISI_VECTOR;
    StoreInstruction(VM_ISI_VECTOR, 0x48000000 | offset);
    slot = (u32)__VMBASEISIExceptionHandler_SetOriginalInstruction;
    StoreInstruction((u32 *)slot, previous);
    slot = (u32)__VMBASEISIExceptionHandler_SetBranchBack;
    back = slot - (u32)(VM_ISI_VECTOR + 1);
    StoreInstruction((u32 *)slot, 0x48000000 | (-back & 0x03ffffff));
}

void __VMBASEDSIServiceExceptionPrep(register OSContext *context);
void __VMBASEDSIExceptionHandler_SetOriginalInstruction(void);
void __VMBASEDSIExceptionHandler_SetBranchBack(void);

#define CURRENT_CONTEXT_PHYSICAL 0xc0
#define CURRENT_CONTEXT_VIRTUAL 0xd4

// Before translation is enabled, preserve the interrupted GPRs and CR in SPRGs.
#define RESTORE_FAULT_STATE() \
    mfsprg r4, 3;             \
    mtcr r4;                  \
    mfsprg r4, 0;             \
    mfsprg r5, 1;             \
    mfsprg r6, 2

static asm void __VMBASEDSIExceptionHandler(void) {
    nofralloc

    mtsprg  0, r4
    mtsprg  1, r5
    mtsprg  2, r6
    mfcr    r4
    mtsprg  3, r4

    // A missing translation in [0x7e000000, 0x80000000) belongs to VM.
    mfdar r5
    li      r6, 0x7e
    slwi    r6, r6, 24
    cmplw   r5, r6
    blt     chain
    mfdar r5
    li      r6, 0x80
    slwi    r6, r6, 24
    cmplw   r5, r6
    bge     chain
    mfdsisr r5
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
    lis     r5, __VMBASEDSIServiceExceptionPrep@ha
    addi    r5, r5, __VMBASEDSIServiceExceptionPrep@l
    mtsrr0  r5
    rfi

chain:
    RESTORE_FAULT_STATE()
    // VM setup fills these two slots with the displaced instruction and branch back.
entry __VMBASEDSIExceptionHandler_SetOriginalInstruction
    nop
entry __VMBASEDSIExceptionHandler_SetBranchBack
    nop
}
void __VMBASEDSIServiceException(OSContext *context, u32 address);

asm void __VMBASEDSIServiceExceptionPrep(register OSContext *context) {
    nofralloc
    OS_EXCEPTION_SAVE_GPRS(context)
    mfdar r4
    b __VMBASEDSIServiceException
}

void __VMBASEDSIServiceException(OSContext *context, u32 address) {
    OSContext temporary;
    OSClearContext(&temporary);
    OSSetCurrentContext(&temporary);
    cbVMSwapPageIn(address);
    OSSetCurrentContext(context);
    OSLoadContext(context);
}

void __VMBASEISIServiceExceptionPrep(register OSContext *context);
void __VMBASEISIExceptionHandler_SetOriginalInstruction(void);
void __VMBASEISIExceptionHandler_SetBranchBack(void);
static asm void __VMBASEISIExceptionHandler(void) {
    nofralloc

    mtsprg  0, r4
    mtsprg  1, r5
    mtsprg  2, r6
    mfcr    r4
    mtsprg  3, r4

    // A missing translation in [0x7e000000, 0x80000000) belongs to VM.
    mfsrr0 r5
    li      r6, 0x7e
    slwi    r6, r6, 24
    cmplw   r5, r6
    blt     chain
    mfsrr0 r5
    li      r6, 0x80
    slwi    r6, r6, 24
    cmplw   r5, r6
    bge     chain
    mfsrr1 r5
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
    lis     r5, __VMBASEISIServiceExceptionPrep@ha
    addi    r5, r5, __VMBASEISIServiceExceptionPrep@l
    mtsrr0  r5
    rfi

chain:
    RESTORE_FAULT_STATE()
    // VM setup fills these two slots with the displaced instruction and branch back.
entry __VMBASEISIExceptionHandler_SetOriginalInstruction
    nop
entry __VMBASEISIExceptionHandler_SetBranchBack
    nop
}
void __VMBASEISIServiceException(OSContext *context);

asm void __VMBASEISIServiceExceptionPrep(register OSContext *context) {
    nofralloc
    OS_EXCEPTION_SAVE_GPRS(context)
    b __VMBASEISIServiceException
}

void __VMBASEISIServiceException(OSContext *context) {
    OSContext temporary;
    OSClearContext(&temporary);
    OSSetCurrentContext(&temporary);
    cbVMSwapPageIn(context->srr0);
    OSSetCurrentContext(context);
    OSLoadContext(context);
}

static inline void CopyInstructions(u32 *vector, const u32 *source, u32 size) {
    u32 count = size / sizeof(u32);
    u32 *address = vector;
    while (count--)
        *address++ = *source++;
    DCFlushRangeNoSync(vector, size);
    __sync();
    InvalidateInstruction(vector, 0);
}

void __VMBASERestoreExceptionHandlers(void) {
    if (g_baseInitialized == TRUE) {
        CopyInstructions(VM_DSI_VECTOR, (const u32 *)__VMBASEDSIExceptionHandler_SetOriginalInstruction, sizeof(u32));
        StoreInstruction(VM_ISI_VECTOR, *((u32 *)__VMBASEISIExceptionHandler_SetOriginalInstruction));
    }
}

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
