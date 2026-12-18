// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLProfiler.h"
#include "EAGLRenderContext.h"
#include "EAGLDraw.h"
#include "EAGLMaterial.h"

using namespace EAGL;

// Only the word at +32 written by the overlay has been identified.
struct ProfilerFontView {
    unsigned char unknown[32];
    unsigned int colour;
};
extern ProfilerFontView* FONTstand;
extern int TIMERhz;
extern "C" unsigned int TIMER_gettick();

void ProfilerRegion::DrawRegions() {
    const float threshold = 0.5f;
    float width, height;
    float extent = 0.0f;
    if (!gViewport) {
        RenderContextBase* context = Device::Get()->GetCurrentRenderContext();
        gViewport = context->NewViewPort();
        context->GetSize(width, height);
        gViewport->SetShape(0.0f, 0.0f, width, height, 0.0f, 1.0f);
        gViewport->SetOrthographicScreenSpace(0.0f, 1.0f);
        gScreenWidth = width;
    }
    if (!gDrawGouraud) {
        gDrawGouraud = new DrawGouraud;
        gDrawGouraud->Init();
        gDrawGouraud->GetState()->SetDepthTestMethod((DepthTestMethod)7);
    }
    gViewport->BeginView();
    if (FONTstand)
        FONTstand->colour = 0xaaaaaaff;
    unsigned int count;
    for (int pass = 0; pass < 3; ++pass) {
        float x = gXPosition;
        float y = gYPosition;
        count = 0;
        for (ProfilerRegion* p = gFirstRegion; p; p = p->next) {
            if (p->inactive < 32 && (!p->lastHidden || p->history[1].total > threshold)) {
                p->DrawRegion(x, y, count, pass, extent);
                x += 34.0f;
                ++count;
            } else {
                p->lastHidden = TIMER_gettick();
            }
        }
        gDrawGouraud->InternalFlush();
    }
    gViewport->EndView();
    if (gAutoCycleHighlight) {
        if (TIMER_gettick() - gTimerTicks >= (unsigned int)TIMERhz) {
            gTimerTicks = TIMER_gettick();
            ++gHighlightPos;
        }
    } else {
        gTimerTicks = TIMER_gettick();
    }
    if (gHighlightPos >= count)
        gHighlightPos = 0;
}
