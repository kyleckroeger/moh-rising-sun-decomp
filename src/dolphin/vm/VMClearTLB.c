// AI-assisted reconstruction of the GR8E69 VMBase hardware interface.
// See docs/research/library-restoration.md.
#include "vm_private.h"

void __VMBASEClearPageFromTLB(u32 address) {
    // Only the low six bits of the virtual page number select a TLB entry.
    register u32 index = address & (63 * VM_PAGE_SIZE);
    asm { tlbsync }
    asm { tlbie index }
}
