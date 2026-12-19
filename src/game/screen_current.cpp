// Codex-assisted adaptation from Frontline src/game/Screen.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#include "Screen.h"

extern CScreen *g_prevScreen;

CScreen *CScreen::SetCurrent() {
    unsigned int w = width;
    int h = height;
    m_sWidth = w;
    m_sHeight = h;
    m_sWidthScale = w * (1.0f / 640.0f);
    m_sHeightScale = h * (1.0f / 448.0f);
    CScreen *previous = m_spScreen;
    if (previous != this) {
        g_prevScreen = previous;
        m_spScreen = this;
    }
    return previous;
}
