// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#include "EAGLProfiler.h"
#include "EAGLDraw.h"
#include "EAGLViewPort.h"
#include "Font.h"

using namespace EAGL;
extern FONT *FONTstand;
extern int TIMERhz;
extern "C" unsigned int TIMER_gettick();
extern "C" void FONT_drawtextfa(FONT *, float, float, const unsigned char *, ...);

static inline Colour Black() {
    Colour c = {0xff};
    return c;
}

static inline void Plot(DrawGouraud *draw, const COORD3 &point, const Colour &c) {
    draw->AddVertex(point, c);
}

void ProfilerRegion::DrawRegion(float x, float y, unsigned int index, int pass, float &extent) {
    struct Point : COORD3 { float w; } vertex;
    bool highlight = false;
    Colour background = {0};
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
            Plot(gDrawGouraud, vertex, Black());
            vertex.x = labelX + dx + w;
            Plot(gDrawGouraud, vertex, Black());
            vertex.x = labelX + dx;
            vertex.y += h;
            Plot(gDrawGouraud, vertex, Black());
            vertex.x = labelX + dx + w;
            Plot(gDrawGouraud, vertex, Black());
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
