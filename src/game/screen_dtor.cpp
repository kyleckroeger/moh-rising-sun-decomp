// AI-assisted GR8E69 reconstruction. See docs/research/frontline-review.md.
#include "Screen.h"

extern CScreen *g_prevScreen;

CScreen::~CScreen() {
    if (m_spScreen == this)
        m_spScreen = g_prevScreen;
    else if (g_prevScreen == this)
        g_prevScreen = 0;
}
