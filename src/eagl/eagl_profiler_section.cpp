// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#include "EAGLProfileTiming.h"

void EAGL::Profiler::OpenProfileSection() {
    StartTiming(*this);
}

void EAGL::Profiler::CloseProfileSection() {
    StopTiming(*this);
}
