// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#ifdef DECOMP_COMPARE
#include "EAGLProfiler.h"
#include "EAGLFrameCycles.h"

using namespace EAGL;
extern int firstFrame __asm__("first.1368");

void Profiler::ProcessProfile() {
    unsigned int duration = EAGLInternal::FrameCycles() - gStartFrameCycleCount;
    gStartFrameCycleCount = EAGLInternal::FrameCycles();
    Profiler scope(gProfiler);
    if (firstFrame) {
        firstFrame = 0;
    } else {
        for (ProfilerRegion *p = ProfilerRegion::gFirstRegion; p; p = p->next)
            p->ProcessRegion(duration);
        if (++ProfilerRegion::gBufferHead >= 32)
            ProfilerRegion::gBufferHead = 0;
        if (gDrawProfile)
            ProfilerRegion::DrawRegions();
    }
    for (ProfilerRegion *p = ProfilerRegion::gFirstRegion; p; p = p->next)
        p->elapsed = 0;
}
#endif
