#ifndef GAME_EAGL_PROFILER_H
#define GAME_EAGL_PROFILER_H
// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLGeoPrimState.h"

namespace EAGL {
class DrawGouraud;
class ViewPort;

class ProfilerRegion {
public:
    const char* name; // Member names inferred from the overlay and sample update.
    struct History {
        float samples[32];
        float total;
    } history[2];
    Colour colour; // +0x10c, sample bar and history trace
    unsigned int elapsed;
    unsigned int peakCycles;
    float peakScaled;
    unsigned int inactive;
    unsigned int lastHidden;
    ProfilerRegion* next;

    static unsigned int gBufferHead;
    static DrawGouraud* gDrawGouraud;
    static int gAutoCycleHighlight;
    static unsigned int gTimerTicks, gHighlightPos;
    static float gScreenWidth, gXPosition, gYPosition;
    static ProfilerRegion* gFirstRegion;
    static ViewPort* gViewport;
    static void ClearHistory(History* records) {
        records[1].total = records[0].total = 0.0f;
        for (int i = 0; i < 32; ++i)
            records[0].samples[i] = records[1].samples[i] = 0.0f;
    }
    ProfilerRegion(const char* text, unsigned int rgba) {
        name = text;
        ClearHistory(history);
        colour.packed = rgba;
        inactive = 32;
        elapsed = 0;
        peakCycles = 0;
        lastHidden = 0;
        peakScaled = 0.0f;
        AddRegionToList();
    }
    ~ProfilerRegion() { RemoveRegionFromList(); }
    void AddRegionToList();
    void RemoveRegionFromList();
    void ProcessRegion(unsigned int);
    void DrawRegion(float, float, unsigned int, int, float&);
    static void DrawRegions();
    // Stand-ins: the constants of dropped functions in profiler_cmn.cpp.
    static float UnknownZero1();
    static float UnknownUnsigned(unsigned int);
    static float UnknownZero2();
};

class Profiler {
public:
    ProfilerRegion* region;
    Profiler* parent;
    Profiler* child;
    unsigned int start;
    int active;
    static int gDrawProfile;
    static int gAverageMode;
    static unsigned int gStartFrameCycleCount;
    static Profiler* gCurrentProfile;
    static ProfilerRegion gProfiler;
    static ProfilerRegion gUnprofiled;
    static Profiler gRoot;
    static void operator delete(void *p, unsigned int n) { EAGLInternal::EAGLFree(p, n); }
    Profiler(ProfilerRegion& target);
    // The constructor's body. Its name is inferred, but it was a function of its own that the compiler read before the
    // two below: it calls them, while the constructor stands behind them, where it would inline them.
    void Enter(ProfilerRegion& target) {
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
    void OpenProfileSection();
    void CloseProfileSection();
    ~Profiler();
    static void ProcessProfile();
};
} // namespace EAGL
#endif
