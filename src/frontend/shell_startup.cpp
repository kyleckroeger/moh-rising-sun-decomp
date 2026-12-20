// AI-assisted GR8E69 reconstruction. See docs/research/frontend-shell-state.md.
#include "PackageHandlers.h"
#include "GameSettings.h"
#include "Screen.h"
#include "GameLoop.h"
#include "Shell.h"

extern unsigned int g_ScreenWidth, g_ScreenHeight;
extern float g_fAuthoredWidth, g_fAuthoredHeight;
extern char *g_LanguageDir[];
extern int g_bInMultiplayerMode, g_bCoopMultiplayer;
extern CStaticScreen g_StaticScreen;

inline void *operator new(unsigned int size, const char *label) {
    return DWI_alloc(label, size, 1024);
}

// Startup indexes 20-byte player records relative to the menu data at +0x3201c.
struct ControllerSetup {
    unsigned char settings[8];
    struct Player {
        SMPPlayerData data;
        unsigned char unknown10[4];
    } players[4];
};
static inline ControllerSetup *ControllerSettings() {
    return (ControllerSetup *)g_GameSettings.profile->unknown_3201c;
}

int ShellManager::Startup(char *screen) {
    unknown_1c = 1;
    g_ScreenWidth = CScreen::m_sWidth;
    g_ScreenHeight = CScreen::m_sHeight;
    viewTransform.BuildScale(g_ScreenWidth / g_fAuthoredWidth, g_ScreenHeight / g_fAuthoredHeight,
                             1.0f, 1.0f);
    viewTransform.AppendTranslate(g_ScreenWidth / 2, g_ScreenHeight / 2, 0.0f);
    engine = new ("source/UserInterface/shellManager.cpp:101") FEngine;
    factory = new ("source/UserInterface/shellManager.cpp:102") ShellFactory;
    loader = new ("source/UserInterface/shellManager.cpp:103") ShellLoader;
    factory->Startup();
    loader->Startup();
    localizer = new ("source/UserInterface/shellManager.cpp:107") FELocalizer;
    if (g_GameSettings.CurrentLevelIsShell())
        InitLocalizer("shell.loc", g_LanguageDir[g_GameSettings.profile->language]);
    else
        InitLocalizer("pause.loc", g_LanguageDir[g_GameSettings.profile->language]);
    unplugged = new ("source/UserInterface/shellManager.cpp:122") CUnplugged;
    unplugged->Init();
    engine->game = this;
    engine->SetExecution(true);
    unknown_3bc8 = 0;
    controllerBad = 0;
    badPort = -1;
    joinScreens = 0;
    ResetActiveControllerIndicies();
    ResetCoopJoinInfo(-1);

    if (g_bInMultiplayerMode) {
        SetNumberJoyPads(g_GameSettings.profile->unknown_3201c[0]);
    } else if (g_bCoopMultiplayer) {
        SetNumberJoyPads(2);
    } else {
        int shell = g_GameFlow.levelIsShell;
        if (shell && !g_GameSettings.WasLastGameSinglePlayer()) {
            g_inputMgr.controllerChecksEnabled = 0;
            unknown_3bc8 = 1;
            int count = g_GameSettings.profile->unknown_3201c[0];
            int mask = 0;
            SetNumberJoyPads(count);
            if (g_GameSettings.profile->field_32074 & 0x40000000) {
                for (int i = 0; i < count; ++i) {
                    SMPPlayerData *player = &ControllerSettings()->players[i].data;
                    g_inputMgr.SetController(i, player->unknown_e[1]);
                    activeControllers[i] = player->unknown_e[1];
                    mask |= 1 << i;
                }
            } else if (g_GameSettings.profile->field_32074 & 0x08000000) {
                for (int i = 0; i < 2; ++i) {
                    ControllerSetup *settings = ControllerSettings();
                    unsigned char index = g_GameSettings.profile->profileIndex[(unsigned char)i];
                    SMPPlayerData *player = &settings->players[index].data;
                    g_inputMgr.SetController(i, player->unknown_e[1]);
                    coopJoin[i].port = player->unknown_e[1];
                    mask |= 1 << i;
                }
            }
            g_GameSettings.profile->unknown_321e5 = mask;
        } else if (g_GameFlow.levelIsShell) {
            g_inputMgr.CheckControllers(false);
        } else {
            signed char port = g_GameSettings.profile->unknown_321e4;
            if (port != -1 && g_StaticScreen.intro != LegalIntro)
                g_inputMgr.SetSPLockedPort(port);
        }
    }
    if (screen)
        engine->QueuePackagePush(screen, 0, 255);
    return 0;
}
