// AI-assisted C reconstruction of the GR8E69 virtual memory map.
// See docs/research/library-restoration.md.
#include "vm_private.h"

extern u32 *g_baseVMtoARAM;
extern u32 *g_baseARAMtoVM;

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
