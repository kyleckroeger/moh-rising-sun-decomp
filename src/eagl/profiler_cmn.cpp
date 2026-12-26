// EAGL's on-screen profiler: timed sections, their history and the overlay. See docs/Rendering.md and
// docs/research/eagl-frame-setup.md.
#include "EAGLGCBuffer.h"
#include "EAGLProfiler.h"
#include "EAGLDrawObject.h"
#include "EAGLFrameCycles.h"
#include "EAGLRenderContext.h"
#include "EAGLMaterial.h"
#include "FontLibrary.h"

using namespace EAGL;

extern FONT *FONTstand;
extern int TIMERhz;
extern "C" unsigned int TIMER_gettick();
extern "C" void FONT_drawtextfa(FONT *, float, float, const unsigned char *, ...);

unsigned int ProfilerRegion::gBufferHead = 0;
DrawGouraud *ProfilerRegion::gDrawGouraud = 0;
int ProfilerRegion::gAutoCycleHighlight = 1;
unsigned int ProfilerRegion::gTimerTicks = 0;
unsigned int ProfilerRegion::gHighlightPos = 0;
float ProfilerRegion::gScreenWidth = 0.0f;
float ProfilerRegion::gXPosition = 40.0f;
float ProfilerRegion::gYPosition = 380.0f;
ProfilerRegion *ProfilerRegion::gFirstRegion = 0;
ViewPort *ProfilerRegion::gViewport = 0;
int Profiler::gDrawProfile = 0;
int Profiler::gAverageMode = 0;
unsigned int Profiler::gStartFrameCycleCount = 0;
Profiler *Profiler::gCurrentProfile = &Profiler::gRoot;
ProfilerRegion Profiler::gProfiler __attribute__((section(".data"))) = ProfilerRegion("PROFILER", 0x00aaaaff);
ProfilerRegion Profiler::gUnprofiled __attribute__((section(".data"))) = ProfilerRegion("UNPROFILED", 0xffff50ff);
Profiler Profiler::gRoot __attribute__((section(".data"))) = Profiler(Profiler::gUnprofiled);

void ProfilerRegion::DrawRegions() {
    const float threshold = 0.5f;
    float width, height;
    float extent = 0.0f;
    if (!gViewport) {
        RenderContextBase* context = Device::Get()->GetCurrentRenderContext();
        gViewport = context->NewViewPort();
        context->GetSize(width, height);
        gViewport->SetShape(0.0f, 0.0f, width, height, 0.0f, 1.0f);
        gViewport->SetOrthographicScreenSpace(0.0f, 1.0f);
        gScreenWidth = width;
    }
    if (!gDrawGouraud) {
        gDrawGouraud = new DrawGouraud;
        gDrawGouraud->Init();
        gDrawGouraud->GetState()->SetDepthTestMethod((DepthTestMethod)7);
    }
    gViewport->BeginView();
    if (FONTstand)
        FONTstand->color = 0xaaaaaaff;
    unsigned int count;
    for (int pass = 0; pass < 3; ++pass) {
        float x = gXPosition;
        float y = gYPosition;
        count = 0;
        for (ProfilerRegion* p = gFirstRegion; p; p = p->next) {
            if (p->inactive < 32 && (!p->lastHidden || p->history[1].total > threshold)) {
                p->DrawRegion(x, y, count, pass, extent);
                x += 34.0f;
                ++count;
            } else {
                p->lastHidden = TIMER_gettick();
            }
        }
        gDrawGouraud->InternalFlush();
    }
    gViewport->EndView();
    if (gAutoCycleHighlight) {
        if (TIMER_gettick() - gTimerTicks >= (unsigned int)TIMERhz) {
            gTimerTicks = TIMER_gettick();
            ++gHighlightPos;
        }
    } else {
        gTimerTicks = TIMER_gettick();
    }
    if (gHighlightPos >= count)
        gHighlightPos = 0;
}

static inline void Record(ProfilerRegion::History* history, unsigned int index,
                          unsigned int elapsed, float value) {
    history[0].total -= history[0].samples[index];
    history[0].samples[index] = (float)elapsed;
    history[0].total += history[0].samples[index];
    history[1].total -= history[1].samples[index];
    history[1].samples[index] = value;
    history[1].total += history[1].samples[index];
}

void ProfilerRegion::ProcessRegion(unsigned int frame) {
    float time = (float)elapsed;
    float value = 0.0f;
    if (!elapsed) {
        if (inactive < 32)
            ++inactive;
    } else {
        if (elapsed > peakCycles)
            peakCycles = elapsed;
        time /= frame;
        value = time * 40.0f;
        inactive = 0;
        if (value > peakScaled)
            peakScaled = value;
    }
    Record(history, gBufferHead, elapsed, value);
}

static inline void Plot(DrawGouraud *draw, const COORD3 &point, const Colour &c) {
    draw->AddVertex(point, c);
}

void ProfilerRegion::DrawRegion(float x, float y, unsigned int index, int pass, float &extent) {
    struct Point : COORD3 { float w; } vertex;
    bool highlight = false;
    Colour background(0);
    if (x > gScreenWidth - 32.0f) {
        float left, top, width, height, near, far;
        gViewport->GetShape(left, top, width, height, near, far);
        while (x > gScreenWidth - 32.0f) {
            if (gYPosition > top + height * 0.5f)
                y -= 52.0f;
            else
                y += 52.0f;
            x -= gScreenWidth - 32.0f - gXPosition;
        }
        left += 1.0f; // The target updates the viewport output here, even though it is no longer read.
    }

    float labelX = x;
    float dx, dy, w, h;
    h = dy = dx = w = 0.0f;
    if (index == gHighlightPos && FONTstand) {
        background.packed = 0x505050ff;
        highlight = true;
        FONT_getrecta(FONTstand, (const unsigned char *)name, &dx, &dy, &w, &h);
    } else {
        background.packed = 0xff;
    }
    if (lastHidden) {
        unsigned int tick = TIMER_gettick();
        if (tick - lastHidden >= (unsigned int)TIMERhz)
            lastHidden = 0;
        else if (tick & 8)
            background.packed = 0xaa0000ff;
    }

    vertex.z = 0.0f;
    vertex.w = 1.0f;
    if (pass == 0) {
        gDrawGouraud->Begin(PRIMITIVE_TRIANGLE_STRIP);
        vertex.x = x;
        vertex.y = y;
        Plot(gDrawGouraud, vertex, background);
        vertex.x = x + 32.0f;
        Plot(gDrawGouraud, vertex, background);
        vertex.x = x;
        vertex.y = y + 40.0f;
        Plot(gDrawGouraud, vertex, background);
        vertex.x = x + 32.0f;
        Plot(gDrawGouraud, vertex, background);
        gDrawGouraud->End();
        if (highlight && FONTstand) {
            if (x > gScreenWidth * 0.5f)
                labelX += 32.0f - w;
            gDrawGouraud->Begin(PRIMITIVE_TRIANGLE_STRIP);
            vertex.x = labelX + dx;
            vertex.y = y + dy + 40.0f + 3.0f;
            Plot(gDrawGouraud, vertex, Colour(0xff));
            vertex.x = labelX + dx + w;
            Plot(gDrawGouraud, vertex, Colour(0xff));
            vertex.x = labelX + dx;
            vertex.y += h;
            Plot(gDrawGouraud, vertex, Colour(0xff));
            vertex.x = labelX + dx + w;
            Plot(gDrawGouraud, vertex, Colour(0xff));
            gDrawGouraud->End();
        }
        float total = history[1].total;
        extent += total;
    }
    float baseY = y + 40.0f;
    if (pass == 1) {
        if (Profiler::gAverageMode) {
            float total = history[1].total;
            if (this == &Profiler::gProfiler)
                total += 1280.0f - extent;
            total *= 1.0f / 32.0f;
            gDrawGouraud->Begin(PRIMITIVE_TRIANGLE_STRIP);
            vertex.x = labelX;
            vertex.y = baseY;
            Plot(gDrawGouraud, vertex, colour);
            vertex.x = labelX + 32.0f;
            Plot(gDrawGouraud, vertex, colour);
            vertex.x = labelX;
            vertex.y = baseY - total;
            Plot(gDrawGouraud, vertex, colour);
            vertex.x = labelX + 32.0f;
            Plot(gDrawGouraud, vertex, colour);
            gDrawGouraud->End();
        } else {
            float offset = 0.0f;
            if (this == &Profiler::gProfiler)
                offset = (1280.0f - extent) * (1.0f / 32.0f);
            History *records = history;
            gDrawGouraud->Begin(PRIMITIVE_LINE_LIST);
            unsigned int i = gBufferHead;
            do {
                vertex.x = labelX;
                vertex.y = baseY;
                Plot(gDrawGouraud, vertex, colour);
                labelX += 1.0f;
                vertex.y = baseY - (records[1].samples[i] + offset);
                Plot(gDrawGouraud, vertex, colour);
                if (++i >= 32) {
                    i = 0;
                }
            } while (i != gBufferHead);
            gDrawGouraud->End();
        }
    }
    gDrawGouraud->InternalFlush();

    if (pass == 2 && FONTstand) {
        float value = history[1].total;
        if (this == &Profiler::gProfiler)
            value += 1280.0f - extent;
        value = value * 100.0f / 1280.0f;
        float tx = labelX + 2.0f;
        float ty = baseY - 40.0f + 5.0f;
        if (value < 0.995f) {
            value *= 100.0f;
            int hundredths = (int)(value + (value >= 0.0f ? 0.5f : -0.5f));
            FONT_drawtextfa(FONTstand, tx, ty, (const unsigned char *)".%02d", hundredths);
        } else if (value < 9.95f) {
            FONT_drawtextfa(FONTstand, tx, ty, (const unsigned char *)"%.1f", value);
        } else {
            FONT_drawtextfa(FONTstand, tx + 4.0f, ty, (const unsigned char *)"%.0f", value);
        }
        if (highlight) {
            if (x > gScreenWidth * 0.5f)
                x += 32.0f - w;
            FONT_drawtextfa(FONTstand, x, baseY + 3.0f, (const unsigned char *)"%s", name);
        }
    }
}

void Profiler::ProcessProfile() {
    static int first = 1;
    unsigned int duration = EAGLInternal::FrameCycles() - gStartFrameCycleCount;
    gStartFrameCycleCount = EAGLInternal::FrameCycles();
    Profiler scope(gProfiler);
    if (first) {
        first = 0;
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



void ProfilerRegion::AddRegionToList() {
    next = gFirstRegion;
    gFirstRegion = this;
}

void ProfilerRegion::RemoveRegionFromList() {
    if (gFirstRegion == this) {
        gFirstRegion = next;
    } else {
        ProfilerRegion* prev = gFirstRegion;
        while (prev->next != this && prev->next)
            prev = prev->next;
        if (prev->next == this)
            prev->next = next;
    }
}


void Profiler::OpenProfileSection() {
    if (!active) {
        gCurrentProfile = this;
        start = EAGLInternal::FrameCycles();
        active = 1;
    }
}

void Profiler::CloseProfileSection() {
    if (active) {
        region->elapsed += EAGLInternal::FrameCycles() - start;
        active = 0;
    }
}

// Three stand-ins for functions that the linker dropped. Their constants, 0.0, an unsigned conversion and 0.0, end the
// file's pool. How they were spread over functions is a guess.
float ProfilerRegion::UnknownZero1() {
    return 0.0f;
}

float ProfilerRegion::UnknownUnsigned(unsigned int value) {
    return value;
}

float ProfilerRegion::UnknownZero2() {
    return 0.0f;
}

Profiler::Profiler(ProfilerRegion& target) {
    Enter(target);
}

Profiler::~Profiler() {
    if (active) {
        CloseProfileSection();
        parent->OpenProfileSection();
    } else if (child) {
        child->parent = parent;
    }
}
