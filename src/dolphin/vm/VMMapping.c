#include "vm_private.h"
#include <dolphin/base/PPCArch.h>
#include <stdio.h>

// AI-assisted C reconstruction of the GR8E69 virtual memory map.
// See docs/research/library-restoration.md.
#define DIRTY_BIT 0x80000000U
#define PAGE_INDEX(addr) (((addr) >> 12) & 0x1fff)
static u32 g_nextARAMPageToCheck;
static u32 g_totalAllocatedVM;
static u32 *g_baseVMtoARAM;
static u32 *g_baseARAMtoVM;

BOOL VMAlloc(u32 address, u32 size) {
    u32 first = VMGetARAMBase() >> 12;
    u32 end = first + (VMGetARAMSize() >> 12);
    u32 offset;

    if (g_nextARAMPageToCheck < first)
        g_nextARAMPageToCheck = first;
    if (g_totalAllocatedVM + size > VMGetARAMSize())
        return FALSE;

    for (offset = 0; offset < size; offset += VM_PAGE_SIZE) {
        u32 page = address + offset;
        do {
            if (++g_nextARAMPageToCheck >= end)
                g_nextARAMPageToCheck = first;
        } while (g_baseARAMtoVM[g_nextARAMPageToCheck]);
        g_baseARAMtoVM[g_nextARAMPageToCheck] = page;
        g_baseVMtoARAM[PAGE_INDEX(page)] = g_nextARAMPageToCheck << 12;
        g_totalAllocatedVM += VM_PAGE_SIZE;
    }
    return TRUE;
}

u32 __VMTranslateVMPageToARAMPage(u32 address) {
    u32 page = g_baseVMtoARAM[PAGE_INDEX(address)] & ~DIRTY_BIT;
    if (page)
        return page;
    __VMMappingErrorAlert(address);
    return 0;
}

BOOL __VMDoesMappingExist(u32 address) {
    return (g_baseVMtoARAM[PAGE_INDEX(address)] & ~DIRTY_BIT) != 0;
}

void __VMMappingErrorAlert(u32 address) {
    char message[1024];
    sprintf(message, "Virtual address (%x) has not been allocated. Call VMAlloc on virtual "
                     "address ranges before using them.", address);
    PPCHalt();
}

void __VMSetARAMPageAsDirty(u32 address) {
    g_baseVMtoARAM[PAGE_INDEX(address)] |= DIRTY_BIT;
}

BOOL __VMIsARAMPageDirty(u32 address) {
    return (g_baseVMtoARAM[PAGE_INDEX(address)] & DIRTY_BIT) != 0;
}

void __VMAllocVirtualToARAMLUT(void) {
    u32 i;
    void *base = OSGetArenaLo();
    g_baseVMtoARAM = (u32 *)base;
    OSSetArenaLo(g_baseVMtoARAM + 8192);
    for (i = 0; i < 8192 * sizeof(u32); i += sizeof(u32))
        *(u32 *)((u8 *)g_baseVMtoARAM + i) = 0;
}

void __VMAllocARAMToVirtualLUT(void) {
    u32 i;
    g_baseARAMtoVM = OSGetArenaLo();
    OSSetArenaLo(g_baseARAMtoVM + 4096);
    for (i = 0; i < 4096 * sizeof(u32); i += sizeof(u32))
        *(u32 *)((u8 *)g_baseARAMtoVM + i) = 0;
}
