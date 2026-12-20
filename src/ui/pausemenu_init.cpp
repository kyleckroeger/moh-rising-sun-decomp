// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#include "GameSettingsViews.h"
#include "Shell.h"
extern "C" void *DWI_alloc(const char *, int, int);
inline void *operator new(unsigned int, void *p) { return p; }
extern int g_iWaitCount;
struct StaticScreenView { unsigned char unknown_0[0x54]; int state; };
extern StaticScreenView g_StaticScreen;

void CPauseMenu::Init() {
    if (!initialized) {
        initialized = 1;
        g_Shell.Startup(0);
        unplugged = new (DWI_alloc("source/UserInterface/PauseMenu.cpp:214", sizeof(CUnplugged), 1024)) CUnplugged();
        unplugged->Init();
        controllingPlayer = 0;
        controllerPort = 0;
        g_iWaitCount = 0;
        unknown_14 = 0;
        enabled = g_StaticScreen.state == 2 ? 0 : 1;
        unknown_84 = 0;
        if (enabled && g_GameSettings.profile->unknown_321e4 == -1) enabled = 0;
    }
    screenName = g_bInMultiplayerMode ? "MPPause.fng" : "Pause.fng";
}
