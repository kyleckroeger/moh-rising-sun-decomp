// AI-assisted C reconstruction of the GR8E69 virtual memory library.
// See docs/research/library-restoration.md.
#include "vm_private.h"
#include <dolphin/ar.h>

u16 __ARGetInterruptStatus(void);
void __ARClearInterrupt(void);

static BOOL g_vmInitialized;
static VMLogCallback g_cbLogStats;
static u32 g_vmNumPagesInMRAM;
static u32 g_vmBaseVMARAM = 0x4000;
static u32 g_vmSizeVMARAM;
static u32 g_vmBaseVMMainMemory;
static u32 g_vmSizeVMMainMemory;

void VMInit(u32 memorySize, u32 aramBase, u32 aramSize) {
    if (!g_vmInitialized) {
        BOOL enabled = OSDisableInterrupts();
        g_vmInitialized = TRUE;
        g_vmBaseVMARAM = aramBase;
        g_vmSizeVMARAM = aramSize;
        g_vmSizeVMMainMemory = memorySize;
        g_vmNumPagesInMRAM = memorySize >> 12;
        VMBASEInit(__VMSwapPageIn);
        __VMAllocVirtualToARAMLUT();
        __VMAllocARAMToVirtualLUT();
        __VMAllocMRAMSwapSpace();
        OSRestoreInterrupts(enabled);
    }
}

void VMQuit(void) {
    if (g_vmInitialized == TRUE) {
        VMBASEQuit();
        __VMSetFreePagesExist(TRUE);
        __VMSetNextPageToSwap(0);
        VMSetPageReplacementPolicy(1);
        g_vmSizeVMMainMemory = 0;
        g_vmBaseVMMainMemory = 0;
        g_vmSizeVMARAM = 0;
        g_vmBaseVMARAM = 0x4000;
        g_vmNumPagesInMRAM = 0;
        g_cbLogStats = NULL;
        g_vmInitialized = FALSE;
    }
}

u32 __VMGetNumPagesInMRAM(void) {
    return g_vmNumPagesInMRAM;
}

u32 VMGetARAMSize(void) {
    return g_vmSizeVMARAM;
}

u32 VMGetARAMBase(void) {
    return g_vmBaseVMARAM;
}

void __VMAllocMRAMSwapSpace(void) {
    g_vmBaseVMMainMemory = (u32)OSGetArenaLo();
    OSSetArenaLo((void *)(g_vmBaseVMMainMemory + g_vmSizeVMMainMemory));
}

void __VMSwapPageIn(u32 address) {
    u32 start = OSTicksToMicroseconds(OSGetTime());
    u32 memory;
    BOOL wrotePage;
    u32 page;
    u32 pageAddress;
    BOOL pending;
    BOOL enabled;
    u32 oldAddress;

    pageAddress = VM_PAGE_ADDRESS(address);
    wrotePage = FALSE;
    page = __VMGetPageToReplace();
    memory = g_vmBaseVMMainMemory + page * VM_PAGE_SIZE;
    oldAddress = VMBASEGetVirtualAddrFromPageInMRAM(page);
    enabled = OSDisableInterrupts();
    while (ARGetDMAStatus()) {}
    pending = __ARGetInterruptStatus();
    if (oldAddress) {
        if (VMBASEIsPageDirty(oldAddress)) {
            __VMSetARAMPageAsDirty(oldAddress);
            wrotePage = TRUE;
            DCFlushRange((void *)memory, VM_PAGE_SIZE);
            ARStartDMAWrite(memory, __VMTranslateVMPageToARAMPage(oldAddress), VM_PAGE_SIZE);
            while (ARGetDMAStatus()) {}
        }
        VMBASEClearPageTableEntry(oldAddress, page);
    }
    if (__VMIsARAMPageDirty(pageAddress)) {
        ARStartDMARead(memory, __VMTranslateVMPageToARAMPage(pageAddress), VM_PAGE_SIZE);
        while (ARGetDMAStatus()) {}
        DCInvalidateRange((void *)memory, VM_PAGE_SIZE);
        ICInvalidateRange((void *)memory, VM_PAGE_SIZE);
    } else if (!__VMDoesMappingExist(pageAddress)) {
        __VMMappingErrorAlert(pageAddress);
    }
    if (!pending)
        __ARClearInterrupt();
    VMBASESetPageTableEntry(pageAddress, memory, page);
    OSRestoreInterrupts(enabled);
    if (g_cbLogStats) {
        u32 elapsed = (u32)OSTicksToMicroseconds(OSGetTime()) - start;
        g_cbLogStats(address, memory, page, elapsed, wrotePage);
    }
}

void __VMSwapPageOut(u32 address) {
    u32 memory = VMBASEGetPhysicalAddrInMRAM(address);
    BOOL pending;
    BOOL enabled = OSDisableInterrupts();

    while (ARGetDMAStatus()) {}
    pending = __ARGetInterruptStatus();
    DCFlushRange((void *)memory, VM_PAGE_SIZE);
    ARStartDMAWrite(memory, __VMTranslateVMPageToARAMPage(address), VM_PAGE_SIZE);
    while (ARGetDMAStatus()) {}
    if (!pending)
        __ARClearInterrupt();
    OSRestoreInterrupts(enabled);
    __VMSetARAMPageAsDirty(address);
}

void VMStoreAllPages(void) {
    VMBASEStoreAllPages(__VMSwapPageOut);
}
