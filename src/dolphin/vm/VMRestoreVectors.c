// AI-assisted C reconstruction. See docs/research/library-restoration.md.
#ifdef DECOMP_COMPARE
#include "vm_private.h"

#define VM_DSI_VECTOR ((u32 *)0x80000300)
#define VM_ISI_VECTOR ((u32 *)0x80000400)

extern BOOL g_baseInitialized;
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

void __VMBASERestoreExceptionHandlers(void) {
    if (g_baseInitialized == TRUE) {
        StoreInstruction(VM_DSI_VECTOR, *((u32 *)__VMBASEDSIExceptionHandler_SetOriginalInstruction));
        StoreInstruction(VM_ISI_VECTOR, *((u32 *)__VMBASEISIExceptionHandler_SetOriginalInstruction));
    }
}
#endif
