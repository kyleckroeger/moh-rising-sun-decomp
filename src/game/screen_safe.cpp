// AI-assisted reconstruction from GR8E69 Screen.cpp. See docs/Rendering.md.
#include "Screen.h"

#ifdef DECOMP_COMPARE
static const float xInset[1] __attribute__((section(".rodata.inset"))) = {0.03515625f};

struct SafeArea {
    int top, left, right, bottom;
};

void CScreen::SetupSafeArea() {
    SafeArea area;
    const float fy = 0.07499999f;
    float dx = xInset[0] * (int)width;
    float dy = height * fy;
    area.top = dy;
    area.left = dx;
    area.right = width - dx;
    area.bottom = height - dy;
    m_2dXScale = (float)(area.right - area.left) / width;
    m_2dYScale = (float)(area.bottom - area.top) / height;
    m_2dXDisp = area.right - width * m_2dXScale;
    m_2dYDisp = area.bottom - height * m_2dYScale;
}
#endif
