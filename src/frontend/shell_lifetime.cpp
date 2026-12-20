// AI-assisted GR8E69 reconstruction. See docs/research/frontend-shell-state.md.
#include "ShellHandlerMap.h"

extern unsigned int g_ScreenWidth, g_ScreenHeight;
extern float g_fAuthoredWidth, g_fAuthoredHeight;


ShellManager::ShellManager() {
    factory = 0;
    loader = 0;
    engine = 0;
    unplugged = 0;
    localizer = 0;
    mpPlayerCount = 0;
    lastStickX = 0;
    lastStickY = 0;
    savedProfilesCRC = 0;
    coopPausePlayer = 0;
    for (int i = 0; i < 64; ++i) {
        contexts[i].transform.BuildIdentity();
        contexts[i].color = SFengColor(1.0f, 1.0f, 1.0f, 1.0f);
    }
    viewTransform.BuildScale(g_ScreenWidth / g_fAuthoredWidth, g_ScreenHeight / g_fAuthoredHeight,
                             1.0f, 1.0f);
    viewTransform.AppendTranslate(g_ScreenWidth / 2, g_ScreenHeight / 2, 0.0f);
    updateOnce = 0;
    unknown_3bf8[0] = unknown_3bf8[1] = 0;
}

ShellManager::~ShellManager() {
    Shutdown();
}
