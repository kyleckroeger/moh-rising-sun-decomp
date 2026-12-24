// AI-assisted C reconstruction. See docs/research/library-restoration.md.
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

static inline void CopyInstructions(u32 *vector, const u32 *source, u32 size) {
    u32 count = size / sizeof(u32);
    u32 *address = vector;
    while (count--)
        *address++ = *source++;
    DCFlushRangeNoSync(vector, size);
    __sync();
    InvalidateInstruction(vector, 0);
}

static inline void StoreInstruction(u32 *address, u32 instruction) {
    *address = instruction;
    DCFlushRangeNoSync(address, sizeof(u32));
    __sync();
    InvalidateInstruction(address, 0);
}

void __VMBASERestoreExceptionHandlers(void) {
    if (g_baseInitialized == TRUE) {
        CopyInstructions(VM_DSI_VECTOR, (const u32 *)__VMBASEDSIExceptionHandler_SetOriginalInstruction, sizeof(u32));
        StoreInstruction(VM_ISI_VECTOR, *((u32 *)__VMBASEISIExceptionHandler_SetOriginalInstruction));
    }
}
