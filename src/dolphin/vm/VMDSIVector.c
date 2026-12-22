// AI-assisted reconstruction of the GR8E69 DSI entry path. See VMFault.inc.
#include "vm_private.h"

void __VMBASEDSIServiceExceptionPrep(register OSContext *context);
void __VMBASEDSIExceptionHandler_SetOriginalInstruction(void);
void __VMBASEDSIExceptionHandler_SetBranchBack(void);

#define VM_HANDLER __VMBASEDSIExceptionHandler
#define VM_PREPARE __VMBASEDSIServiceExceptionPrep
#define VM_ORIGINAL __VMBASEDSIExceptionHandler_SetOriginalInstruction
#define VM_BRANCH_BACK __VMBASEDSIExceptionHandler_SetBranchBack
#define READ_FAULT_ADDRESS mfdar
#define READ_FAULT_STATUS mfdsisr
#include "VMFault.inc"
