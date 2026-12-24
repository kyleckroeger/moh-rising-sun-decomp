// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#include "EAGLProfileTiming.h"

EAGL::Profiler::~Profiler() {
    LeaveProfile(*this);
}
