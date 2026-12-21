// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#ifdef DECOMP_COMPARE
#include "EAGLProfileTiming.h"

EAGL::Profiler::~Profiler() {
    LeaveProfile(*this);
}
#endif
