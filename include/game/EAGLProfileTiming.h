// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#ifndef GAME_EAGL_PROFILE_TIMING_H
#define GAME_EAGL_PROFILE_TIMING_H
#include "EAGLProfiler.h"
#include "EAGLFrameCycles.h"

namespace EAGL {
static inline void StartTiming(Profiler &p) {
    if (!p.active) {
        Profiler::gCurrentProfile = &p;
        p.start = EAGLInternal::FrameCycles();
        p.active = 1;
    }
}

static inline void StopTiming(Profiler &p) {
    if (p.active) {
        p.region->elapsed += EAGLInternal::FrameCycles() - p.start;
        p.active = 0;
    }
}

static inline void LeaveProfile(Profiler &p) {
    if (p.active) {
        StopTiming(p);
        StartTiming(*p.parent);
    } else if (p.child) {
        p.child->parent = p.parent;
    }
}
}
#endif
