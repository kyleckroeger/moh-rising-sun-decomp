// AI-assisted GR8E69 reconstruction. See docs/research/device-and-queue.md.
#include "EAGLRenderContext.h"
#include "SNDebugBreak.h"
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
        SNDebugBreak();
    }
}
