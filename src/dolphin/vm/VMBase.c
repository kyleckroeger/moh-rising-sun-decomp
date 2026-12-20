// AI-assisted C reconstruction of the GR8E69 virtual memory library.
// See docs/research/library-restoration.md.
#include "vm_private.h"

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
