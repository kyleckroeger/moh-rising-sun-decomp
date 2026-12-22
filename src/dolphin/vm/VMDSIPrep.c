// AI-assisted reconstruction of the GR8E69 DSI entry path. See docs/research/library-restoration.md.
#include "vm_private.h"
#include <dolphin/base/PPCArch.h>
#include <dolphin/os/OSException.h>

void __VMBASEDSIServiceException(OSContext *context, u32 address);
void __VMBASEDSIServiceExceptionPrep(register OSContext *context);

asm void __VMBASEDSIServiceExceptionPrep(register OSContext *context) {
    nofralloc
    OS_EXCEPTION_SAVE_GPRS(context)
    mfdar r4
    b __VMBASEDSIServiceException
}
