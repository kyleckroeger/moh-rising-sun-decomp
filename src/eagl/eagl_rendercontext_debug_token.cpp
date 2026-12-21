// AI-assisted GR8E69 reconstruction. See docs/research/device-and-queue.md.
#ifdef DECOMP_COMPARE
#include "EAGLRenderContext.h"
#include <dolphin/gx/GXManage.h>

using namespace EAGL;

void RenderContextExtension::SendDebugToken() {
    typedef EAGLInternal::RenderContextPrivate State;
    if (State::gCurrentToken == 0xdfff)
        State::gCurrentToken = 0x8000;
    ++State::gCurrentToken;
    GXSetDrawSync(State::gCurrentToken);
    if (State::gCurrentToken == State::gBreakToken && --State::gBreakTokenCount <= 0) {
        PrintMessage(0, "EAGL::RenderContextExtension::SendDebugToken -- Your token breakpoint has been reached.\n");
        // The original executes the debugger breakpoint word 0x00000001 here.
        // This comparison covers the countdown and message but cannot trap.
    }
}
#endif
