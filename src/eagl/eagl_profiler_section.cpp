// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#ifdef DECOMP_COMPARE
#include "EAGLProfileTiming.h"

void EAGL::Profiler::OpenProfileSection() {
    StartTiming(*this);
}

void EAGL::Profiler::CloseProfileSection() {
    StopTiming(*this);
}
#endif
