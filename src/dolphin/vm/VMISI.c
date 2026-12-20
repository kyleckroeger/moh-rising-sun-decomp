// AI-assisted C reconstruction of the GR8E69 virtual memory library.
// See docs/research/library-restoration.md.
#include "vm_private.h"

extern VMSwapCallback cbVMSwapPageIn;
void __VMBASEISIServiceException(OSContext *context);

void __VMBASEISIServiceException(OSContext *context) {
    OSContext temporary;
    OSClearContext(&temporary);
    OSSetCurrentContext(&temporary);
    cbVMSwapPageIn(context->srr0);
    OSSetCurrentContext(context);
    OSLoadContext(context);
}
