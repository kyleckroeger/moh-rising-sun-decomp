// AI-assisted GR8E69 reconstruction. See docs/research/frontend-menu-events.md.
// HandlerSaveSlotSelect, the save slot screen; see docs/Frontend.md.
#include "FEString.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "FEImage.h"
#include "PackageHandlers.h"
#include "GameSettings.h"
#include "GameSettingsViews.h"
#include "PauseMenu.h"
#include <string.h>
#include <stdio.h>

HandlerSaveSlotSelect::HandlerSaveSlotSelect() {}
HandlerSaveSlotSelect::~HandlerSaveSlotSelect() {}
void HandlerSaveSlotSelect::Push() { HandlerSaveSlotBase::Push("SaveSlotSelect.fng"); }

void HandlerSaveSlotSelect::OnAccept() {
    unsigned int player = 0;
    if (g_Shell.inCoop) {
        player = !shell->IsCoopOnTop(package->controlMask);
    } else if (g_Shell.inMultiplayer) {
        int joined = g_Shell.coopJoinBits;
        int index = 0;
        player = package->controlMask;
        int i = 0;
        for (i = 0; i < 4; ++i) {
            if ((joined >> i) & 1) {
                if (player & (1 << i)) {
                    player = index;
                    break;
                }
                ++index;
            }
        }
    }
    g_GameSettings.StoreSaveData(GetSelection(), player);
    Swap("SaveProfile.fng", package);
}

void HandlerSaveSlotSelect::OnCancel() { Pop(); }
void HandlerSaveSlotSelect::OnPop() { g_PauseScreen.inMenu = 0; }
