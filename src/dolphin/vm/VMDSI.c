// AI-assisted C reconstruction of the GR8E69 virtual memory library.
// See docs/research/library-restoration.md.
#include "vm_private.h"

extern VMSwapCallback cbVMSwapPageIn;
void __VMBASEDSIServiceException(OSContext *context, u32 address);

void __VMBASEDSIServiceException(OSContext *context, u32 address) {
    OSContext temporary;
    OSClearContext(&temporary);
    OSSetCurrentContext(&temporary);
    cbVMSwapPageIn(address);
    OSSetCurrentContext(context);
    OSLoadContext(context);
}
