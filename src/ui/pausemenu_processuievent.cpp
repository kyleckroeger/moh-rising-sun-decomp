// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#include "GameSettingsViews.h"
#include "Shell.h"
extern "C" void *DWI_alloc(const char *, int, int);
void SOUND_PauseAll(bool);
int PlayScriptedSoundFromCode(char *);
void WaitScreen();
inline void *operator new(unsigned int, void *p) { return p; }
extern int g_iWaitCount;
// The field InitStatic sets; only its comparison with 2 is known here.
struct StaticScreenView { unsigned char unknown_0[0x54]; int state; };
extern StaticScreenView g_StaticScreen;
extern IMovingSceneNode *g_pTriggeringPlayer;
class HandlerSaveSlotSelect { public: static void Push(); };
#include "FEngObjects.h"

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
