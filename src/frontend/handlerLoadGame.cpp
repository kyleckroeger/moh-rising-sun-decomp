// HandlerLoadGame, the load game overlay; see docs/Frontend.md.
// AI-assisted GR8E69 reconstruction; see docs/research/frontend-screens.md.
#include "FEString.h"
#include "profile.h"
#include <map>
#include "FESimpleImage.h"
#include "FEImage.h"
#include "PackageHandlers.h"
#include "GameSettings.h"
#include "GameSettingsViews.h"
#include "PauseMenu.h"
#include "Shell.h"

enum GcSwapDiscsMode { GcSwapDiscsMode0 = 0 };
int LevelExistsOnCurrentDisc(int, int);
int SwapDiscs(GcSwapDiscsMode);
HandlerLoadGame::HandlerLoadGame() {}
HandlerLoadGame::~HandlerLoadGame() {}
int HandlerLoadGame::HandleEvent(unsigned int event, FEObject *object, unsigned long param) {
    if (event == FEHashUpper("Init Profile Name")) {
        SetProfileNameOnScreen(g_Shell.coopPausePlayer);
        HandlerCoopGameOptions::mSaveSlot = -1;
    } else {
        HandlerSaveSlotBase::HandleEvent(event, object, param);
    }
    return 0;
}

extern int g_bCoopMultiplayer;
int LevelExistsOnCurrentDisc(int, int);
int SwapDiscs(GcSwapDiscsMode);
void HandlerLoadGame::OnAccept() {
    unsigned int player = (g_bCoopMultiplayer || g_Shell.inCoop) ? g_Shell.coopPausePlayer : 0;
    SSaveData *save = g_GameSettings.GetSaveData(GetSelection(), player);
    if (save->mission && save->level) {
        if (!IsValidLoadGameType(save->mission)) {
            engine->QueueMessage(FEHashUpper("Invalid Load Game"), 0, package, (FEObject *)-3, 0);
        } else {
            bool different = false;
            int shell = g_GameFlow.levelIsShell;
            int mission = save->mission, level = save->level;
            if (shell || mission != g_GameSettings.profile->saveData.mission || level != g_GameSettings.profile->saveData.level)
                different = true;
            if (LevelExistsOnCurrentDisc(mission, level) || !SwapDiscs((GcSwapDiscsMode)1)) {
                if (save->mission == 5 && g_GameFlow.levelIsShell) HandlerCoopGameOptions::mSaveSlot = GetSelection();
                else g_GameSettings.RestoreSaveData(GetSelection(), 0);
                g_GameSettings.SetNextMissionAndLevel(save->mission, save->level, save->savePointID);
                g_PauseScreen.UnpauseGame();
                if (save->mission != 5) {
                    if (different) {
                        g_GameFlow.startingMP = 1;
                        if (save->mission == 1) {
                            signed char device = g_Shell.GetIndexPadLastPressedAccept();
                            if (device != -1) g_GameSettings.profile->unknown_321e4 = g_inputMgr.GetPortNum(device);
                        }
                    } else g_GameFlow.unknown_10 = 1;
                    if (save->mission != 5) return;
                }
                if (g_GameFlow.levelIsShell) {
                    engine->RecordPackageMarker("LoadGameOverlay.fng"); engine->QueuePackageSwitch("CoopGameOptions.fng", package);
                }
            }
        }
    }
}
