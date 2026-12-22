// AI-assisted reconstruction of the GR8E69 ISI entry path. See docs/research/library-restoration.md.
#include "vm_private.h"
#include <dolphin/base/PPCArch.h>
#include <dolphin/os/OSException.h>

void __VMBASEISIServiceException(OSContext *context);
void __VMBASEISIServiceExceptionPrep(register OSContext *context);

asm void __VMBASEISIServiceExceptionPrep(register OSContext *context) {
    nofralloc
    OS_EXCEPTION_SAVE_GPRS(context)
    b __VMBASEISIServiceException
}
