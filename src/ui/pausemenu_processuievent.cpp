// AI-assisted GR8E69 reconstruction. See docs/research/frontend-shell-state.md and frontend-mp-options.md.
#include "PauseMenu.h"
#include "ShellManager.h"
#include "Shell.h"
#include "GameSettingsViews.h"
#include "Camera.h"
#include "Viewport.h"
#include "LoopScreen.h"
#include "DrawContext.h"
#include "FrameSound.h"

int PlayScriptedSoundFromCode(char *);
extern float g_frameDel;
extern "C" void SYNCTASK_run(int);
void SoundSync();
void WaitScreen();

static const float menuTicks[] __attribute__((section(".rodata.ticks"))) = {20.0f};

static inline void PrepareView(CCamera &camera, CScreen &screen) {
    camera.frustum.Set(camera, screen, g_viewport);
    camera.frustum.Transform(camera.localToWorld);
}

static inline void ProcessMenu(ShellManager &shell, unsigned int ticks) {
    shell.Process(ticks);
}

void CPauseMenu::DoGameloop(const char *name) {
    int savedPause = paused;
    int reset = 0;
    paused = 1;
    while (unknown_4) {
        g_inputMgr.Update(g_frameDel);
        ServiceSound(g_SoundMan, g_frameDel);
        if (g_Shell.HasScreen(screenName)) {
            ProcessMenu(g_Shell, 20);
            ProcessMenu(g_Shell, 20);
            ProcessMenu(g_Shell, 20);
            ProcessMenu(g_Shell, 20);
            ProcessMenu(g_Shell, 20);
            Reset(name, true);
        } else if (!reset) {
            reset = 1;
            Reset(name, true);
        }
        ProcessMenu(g_Shell, (int)(g_frameDel * menuTicks[0]));
        g_viewport.SetRect(0.0f, 0.0f, CScreen::m_sWidth, CScreen::m_sHeight);
        PrepareView(g_camera, g_screen);
        UpdateUnplugged();
        g_screen.GetOrthographicDrawContext()->BeginDraw(false);
        g_Shell.Draw();
        DrawUnplugged();
        g_screen.GetOrthographicDrawContext()->EndDraw();
        g_Shell.PerformPostDrawUpdates();
        SYNCTASK_run(0);
        SoundSync();
        WaitScreen();
    }
    paused = savedPause;
}

void CPauseMenu::ProcessUIEvent(unsigned int, unsigned int, FEObject *, FEPackage *) {}
void CPauseMenu::ProcessSoundEvent(unsigned int message, unsigned int, FEObject *, FEPackage *) {
    if (message == 0x0c407210 || message == 0xabc08912) PlayScriptedSoundFromCode("PauseButton");
}

extern int iUnpluggedPlayerID asm("iUnpluggedPlayerID.9249");

int CPauseMenu::UpdateUnplugged() {
    if (!initialized) return 0;
    int pause = paused;
    if (g_bInMultiplayerMode || g_bCoopMultiplayer) {
        for (int player = 0; player < g_NumPlayers; ++player) {
            CInputManager &input = g_inputMgr;
            unsigned char port = input.GetPortNum(player);
            if (input.GetCurrentState(port) == 2) {
                if (iUnpluggedPlayerID == player) unknown_6c = 0;
                if (input.GetValue(player, 112) && !inMenu && unknown_14) {
                    if (paused) {
                        if (player == (signed char)controllingPlayer) {
                            PlayScriptedSoundFromCode("PauseButton");
                            pause = 0;
                            break;
                        }
                    } else {
                        controllingPlayer = player;
                        controllerPort = port;
                        pause = 1;
                        break;
                    }
                }
            }
        }
    } else {
        CInputManager &input = g_inputMgr;
        unknown_6c = 0;
        controllerPort = -1;
        if (input.GetCurrentState(input.GetPortNum(0)) == 2 || !enabled) {
            unknown_6c = 0;
            if (!enabled && input.CheckControllers(false)) {
                enabled = 1;
                unknown_84 = 1;
            }
            if (unknown_84) {
                signed char port = g_inputMgr.field2400;
                if (port != -1) {
                    g_inputMgr.SetSPLockedPort(port);
                    g_GameSettings.profile->unknown_321e4 = port;
                    unknown_84 = 0;
                }
            }
            if (g_inputMgr.GetValue(0, 112) && !inMenu && unknown_14) {
                PlayScriptedSoundFromCode("PauseButton");
                pause = paused ^ 1;
            }
        }
    }
    return pause;
}
