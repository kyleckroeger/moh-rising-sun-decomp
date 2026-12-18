#ifndef GAME_EAGL_PROFILER_H
#define GAME_EAGL_PROFILER_H
// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.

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
    unsigned int unknown_10c;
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
    void AddRegionToList();
    void RemoveRegionFromList();
    void ProcessRegion(unsigned int);
    void DrawRegion(float, float, unsigned int, int, float&);
    static void DrawRegions();
};

class Profiler {
public:
    ProfilerRegion* region;
    Profiler* parent;
    Profiler* child;
    unsigned int start;
    int active;
    static int gDrawProfile;
    static unsigned int gStartFrameCycleCount;
    static Profiler* gCurrentProfile;
    static ProfilerRegion gProfiler;
    Profiler(ProfilerRegion&);
    ~Profiler();
    void OpenProfileSection();
    void CloseProfileSection();
    static void ProcessProfile();
};
} // namespace EAGL
#endif
