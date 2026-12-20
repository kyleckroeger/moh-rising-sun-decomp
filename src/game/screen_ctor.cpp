// AI-assisted reconstruction from GR8E69 Screen.cpp. See docs/Rendering.md.
#include "Screen.h"
#include "Color.h"

CScreen::CScreen(EScreenWidth w, int h, EFrameFormat frame, EDepthFormat depth)
    : clear(true) {
    CColor &color = *(CColor *)&clearColor;
    color.r = 0;
    color.g = 0;
    color.b = 0;
    color.a = 255;
    width = w;
    height = h;
    frameFormat = frame;
    depthFormat = depth;
    field08 = 0;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    viewToScreenValid = 0;
}
