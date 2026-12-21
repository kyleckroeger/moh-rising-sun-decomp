// AI-assisted GR8E69 reconstruction. See docs/research/frontend-shell-state.md.
#include "FengInterface.h"
#include "Screen.h"

extern unsigned int g_ScreenWidth, g_ScreenHeight;
extern float g_fAuthoredWidth, g_fAuthoredHeight;

CFengInterface::CFengInterface(FEngine *owner) {
    g_ScreenWidth = CScreen::m_sWidth;
    g_ScreenHeight = CScreen::m_sHeight;
    contexts[0].transform.BuildIdentity();
    contexts[0].color = SFengColor(1.0f, 1.0f, 1.0f, 1.0f);
    viewTransform.BuildScale(g_ScreenWidth / g_fAuthoredWidth, g_ScreenHeight / g_fAuthoredHeight,
                             1.0f, 1.0f);
    viewTransform.AppendTranslate(g_ScreenWidth / 2, g_ScreenHeight / 2, 0.0f);
    engine = owner;
    bigFile = 0;
    lastStickX = 0;
    lastStickY = 0;
}
