// AI-assisted reconstruction of the GR8E69 VMBase hardware interface.
// See docs/research/library-restoration.md.
#include "vm_private.h"

void __VMBASEInvalidateEntireTLB(void) {
    register u32 index = 0;
    u32 i;

    asm { tlbsync }
    for (i = 0; i < 64; ++i) {
        asm { tlbie index }
        index += VM_PAGE_SIZE;
    }
}
