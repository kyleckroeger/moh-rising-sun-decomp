// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLRenderContext.h"
#include <dolphin/gx/GXPerf.h>

using namespace EAGL;
using namespace EAGLInternal;

void RenderContextPrivate::ReceiveToken(unsigned short token) {
    if (token == 0x8000) {
        gWaitingForEndFrameToken = 0;
        return;
    }
    gLastToken = token;
    if ((token & 0xf000) == 0x4000) {
        unsigned int index = token & 0xfff;
        u32 topIn, topOut, bottomIn, bottomOut, clear, clocks;
        GXReadPixMetric(&topIn, &topOut, &bottomIn, &bottomOut, &clear, &clocks);
        gPixPassedZTest[index] = bottomOut + topOut;
        gPixSubmitted[index] = bottomIn + topIn;
        gVisibilityValid[index] = 1;
        ReleaseGPBreakPoint();
    }
}
