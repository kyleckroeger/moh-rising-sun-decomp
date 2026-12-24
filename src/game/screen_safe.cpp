// AI-assisted reconstruction from GR8E69 Screen.cpp. See docs/Rendering.md.
#include "Screen.h"

static const float xInset[1] __attribute__((section(".rodata.inset"))) = {0.03515625f};

struct SafeArea {
    int top, left, right, bottom;
};

struct ScreenDimension { float value; };

void CScreen::SetupSafeArea() {
    SafeArea area;
    const float fy = 0.07499999f;
    ScreenDimension w = { (float)(int)width };
    ScreenDimension h = { (float)height };
    ScreenDimension dx = { xInset[0] };
    ScreenDimension dy = { fy };
    dx.value *= w.value;
    dy.value *= h.value;

    area.top = dy.value;
    area.left = dx.value;
    area.right = width - dx.value;
    area.bottom = height - dy.value;
    m_2dXScale = (float)(area.right - area.left) / width;
    m_2dYScale = (float)(area.bottom - area.top) / height;
    m_2dXDisp = area.right - width * m_2dXScale;
    m_2dYDisp = area.bottom - height * m_2dYScale;
}
