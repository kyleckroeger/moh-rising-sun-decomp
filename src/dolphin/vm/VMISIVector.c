// AI-assisted reconstruction of the GR8E69 ISI entry path. See VMFault.inc.
#include "vm_private.h"

void __VMBASEISIServiceExceptionPrep(register OSContext *context);
void __VMBASEISIExceptionHandler_SetOriginalInstruction(void);
void __VMBASEISIExceptionHandler_SetBranchBack(void);

#define VM_HANDLER __VMBASEISIExceptionHandler
#define VM_PREPARE __VMBASEISIServiceExceptionPrep
#define VM_ORIGINAL __VMBASEISIExceptionHandler_SetOriginalInstruction
#define VM_BRANCH_BACK __VMBASEISIExceptionHandler_SetBranchBack
#define READ_FAULT_ADDRESS mfsrr0
#define READ_FAULT_STATUS mfsrr1
#include "VMFault.inc"
