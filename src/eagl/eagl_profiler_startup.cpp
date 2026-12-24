// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#include "EAGLProfileTiming.h"
#include "StaticInitialization.h"

using namespace EAGL;

static inline void ClearHistory(ProfilerRegion::History *history) {
    history[1].total = history[0].total = 0.0f;
    for (int i = 0; i < 32; ++i)
        history[0].samples[i] = history[1].samples[i] = 0.0f;
}

static inline void InitRegion(ProfilerRegion &r, const char *name, unsigned int colour) {
    r.name = name;
    ClearHistory(r.history);
    r.colour.packed = colour;
    r.inactive = 32;
    r.elapsed = 0;
    r.peakCycles = 0;
    r.lastHidden = 0;
    r.peakScaled = 0.0f;
    r.AddRegionToList();
}

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority != 65535)
        return;
    if (start) {
        InitRegion(Profiler::gProfiler, "PROFILER", 0x00aaaaff);
        InitRegion(Profiler::gUnprofiled, "UNPROFILED", 0xffff50ff);
        Profiler &root = Profiler::gRoot;
        root.region = &Profiler::gUnprofiled;
        root.child = 0;
        root.active = 0;
        if (Profiler::gCurrentProfile->region != &Profiler::gProfiler) {
            root.parent = Profiler::gCurrentProfile;
            root.parent->child = &root;
            root.parent->CloseProfileSection();
            root.OpenProfileSection();
        }
    } else {
        LeaveProfile(Profiler::gRoot);
        Profiler::gUnprofiled.RemoveRegionFromList();
        Profiler::gProfiler.RemoveRegionFromList();
    }
}
