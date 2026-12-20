// AI-assisted C reconstruction of the GR8E69 virtual memory library.
// See docs/research/library-restoration.md.
#include "vm_private.h"

extern VMSwapCallback cbVMSwapPageIn;
extern u8 *g_vmBaseLockedPageTable;
extern u32 *g_vmBaseVMReversePageTable;
extern VMPageEntry *g_vmBasePageTable;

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
