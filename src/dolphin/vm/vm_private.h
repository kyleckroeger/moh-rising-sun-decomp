// AI-assisted C reconstruction of the GR8E69 virtual memory library.
// See docs/research/library-restoration.md.
#ifndef RS_VM_PRIVATE_H
#define RS_VM_PRIVATE_H

#include <dolphin/types.h>
#include <dolphin/os.h>

#define VM_PAGE_SIZE 4096U
#define VM_PAGE_ADDRESS(address) ((address) & ~(VM_PAGE_SIZE - 1))

typedef void (*VMSwapCallback)(u32 address);
typedef void (*VMLogCallback)(u32 address, u32 memory, u32 page, u32 usec, BOOL wrotePage);

void VMInit(u32 memorySize, u32 aramBase, u32 aramSize);
void VMQuit(void);
u32 __VMGetNumPagesInMRAM(void);
u32 VMGetARAMSize(void);
u32 VMGetARAMBase(void);
void __VMAllocMRAMSwapSpace(void);
void __VMSwapPageIn(u32 address);
void __VMSwapPageOut(u32 address);
void VMStoreAllPages(void);

void VMSetPageReplacementPolicy(s32 policy);
void __VMSetNextPageToSwap(u32 page);
void __VMSetFreePagesExist(BOOL exist);
u32 __VMGetPageToReplace(void);
u32 __VMPageReplacementLRU(void);
u32 __VMPageReplacementRandom(void);
u32 __VMPageReplacementFIFO(void);

BOOL VMAlloc(u32 address, u32 size);
u32 __VMTranslateVMPageToARAMPage(u32 address);
BOOL __VMDoesMappingExist(u32 address);
void __VMMappingErrorAlert(u32 address);
void __VMSetARAMPageAsDirty(u32 address);
BOOL __VMIsARAMPageDirty(u32 address);
void __VMAllocVirtualToARAMLUT(void);
void __VMAllocARAMToVirtualLUT(void);

void VMBASEInit(VMSwapCallback swapIn);
void VMBASEQuit(void);
void VMBASESetPageTableEntry(u32 address, u32 memory, u32 page);
void VMBASEClearPageTableEntry(u32 address, u32 page);
BOOL VMBASEIsPageValid(u32 address);
BOOL VMBASEIsPageReferenced(u32 address);
BOOL VMBASEIsPageDirty(u32 address);
void VMBASESetPageReferenced(u32 address, BOOL referenced);
u32 VMBASEGetPhysicalAddrInMRAM(u32 address);
u32 VMBASEGetVirtualAddrFromPageInMRAM(u32 page);
BOOL VMBASEIsPageLocked(u32 page);
void VMBASEStoreAllPages(VMSwapCallback swapOut);

#define VM_PTE_VALID 0x80000000U
#define VM_PTE_REFERENCED 0x100
#define VM_PTE_DIRTY 0x80
#define VM_PTE_PHYSICAL 0x0ffff000
#define VM_TABLE_SIZE 0x10000U
#define VM_LOCKED_SIZE 0x1000U
#define VM_REVERSE_SIZE 0x4000U

typedef struct VMPageEntry {
    u32 tag;
    u32 mapping;
} VMPageEntry;

void VMBASESetPageLocked(u32 page, BOOL locked);
void __VMBASESetVirtualAddressForPageInMRAM(u32 page, u32 address);
void __VMBASESetSwapPageCallback(VMSwapCallback callback);
void __VMBASEInitPageTable(void);
void __VMBASEInitLockedPageTable(void);
void __VMBASEInitReversePageTable(void);
void __VMBASEInvalidatePageTable(void);
void __VMBASEInvalidateLockedPageTable(void);
void __VMBASEInvalidateReversePageTable(void);
VMPageEntry *__VMBASEVirtualAddrToPageTableAddr(u32 address);
u32 __VMBASEPageTableAddrToVirtualAddr(VMPageEntry *entry);
void __VMBASEClearPageFromTLB(u32 address);
void __VMBASEInvalidateEntireTLB(void);
void __VMBASESetupVMRegisters(void);
void __VMBASESetupExceptionHandlers(void);
void __VMBASERestoreExceptionHandlers(void);
void __VMBASERestoreVMRegisters(void);

#endif
