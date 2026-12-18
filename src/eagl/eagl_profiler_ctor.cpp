// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLProfiler.h"

using namespace EAGL;

Profiler::Profiler(ProfilerRegion& target) {
    region = &target;
    child = 0;
    active = 0;
    if (gCurrentProfile->region != &gProfiler) {
        parent = gCurrentProfile;
        parent->child = this;
        parent->CloseProfileSection();
        OpenProfileSection();
    }
}
