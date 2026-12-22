// AI-assisted C reconstruction. See docs/research/library-restoration.md.
#include "vm_private.h"

#define VM_DSI_VECTOR ((u32 *)0x80000300)
#define VM_ISI_VECTOR ((u32 *)0x80000400)

extern void __VMBASEDSIExceptionHandler(void);
extern void __VMBASEISIExceptionHandler(void);
extern void __VMBASEDSIExceptionHandler_SetBranchBack(void);
extern void __VMBASEISIExceptionHandler_SetBranchBack(void);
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

void __VMBASESetupExceptionHandlers(void) {
    u32 previous;
    u32 offset;
    u32 back;
    u32 slot;

    // Save each displaced word and continue from the next word on a non-VM fault.
    previous = *VM_DSI_VECTOR;
    offset = (u32)__VMBASEDSIExceptionHandler - (u32)VM_DSI_VECTOR;
    StoreInstruction(VM_DSI_VECTOR, 0x48000000 | offset);
    slot = (u32)__VMBASEDSIExceptionHandler_SetOriginalInstruction;
    StoreInstruction((u32 *)slot, previous);
    slot = (u32)__VMBASEDSIExceptionHandler_SetBranchBack;
    back = slot - (u32)(VM_DSI_VECTOR + 1);
    StoreInstruction((u32 *)slot, 0x48000000 | (-back & 0x03ffffff));

    previous = *VM_ISI_VECTOR;
    offset = (u32)__VMBASEISIExceptionHandler - (u32)VM_ISI_VECTOR;
    StoreInstruction(VM_ISI_VECTOR, 0x48000000 | offset);
    slot = (u32)__VMBASEISIExceptionHandler_SetOriginalInstruction;
    StoreInstruction((u32 *)slot, previous);
    slot = (u32)__VMBASEISIExceptionHandler_SetBranchBack;
    back = slot - (u32)(VM_ISI_VECTOR + 1);
    StoreInstruction((u32 *)slot, 0x48000000 | (-back & 0x03ffffff));
}
