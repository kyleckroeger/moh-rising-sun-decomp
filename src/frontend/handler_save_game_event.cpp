// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#ifdef DECOMP_COMPARE
#include "PackageHandlers.h"
#include "GameSettings.h"
#include "MemoryCardDevice.h"

extern int g_bCoopMultiplayer;
extern unsigned long showUnavailable asm("uSHOW.3609");
extern int showUnavailableGuard asm("_.tmp_21.3610");
extern unsigned long showFailed asm("uSHOW.3611");
extern int showFailedGuard asm("_.tmp_22.3612");

int PackageHandler::HandleSaveGameEvent(unsigned int event, FEObject *) {
    if (event == FEHashUpper("Determine Back Package")) {
        if (g_Shell.inMultiplayer || g_Shell.inCoop)
            engine->QueueMessage(FEHashUpper("Back Coop"), 0, package, (FEObject *)-3, 0);
        else
            engine->QueueMessage(FEHashUpper("Back Single"), 0, package, (FEObject *)-3, 0);
    }
    if (event == FEHashUpper("Game Save Current Profile")) {
        unsigned int player = (g_bCoopMultiplayer || g_Shell.inCoop) ? g_Shell.coopPausePlayer : 0;
        if (g_Shell.inCoop)
            player = !shell->IsCoopOnTop(package->controlMask);
        else if (g_Shell.inMultiplayer) {
            int joined = g_Shell.coopJoinBits;
            int index = 0;
            player = package->controlMask;
            for (int i = 0; i < 4; ++i) {
                if ((joined >> i) & 1) {
                    if (player & (1 << i)) {
                        player = index;
                        break;
                    }
                    ++index;
                }
            }
        }
        g_GameSettings.CalculateCumulativeStats();
        int result = 1;
        int device = g_GameSettings.GetProfile(player)->device;
        if (device != 0xbad) {
            if (g_hMemoryCard->GetDevice(device)->IsSelectable())
                result = g_hMemoryCard->Save(*g_GameSettings.GetProfile(player));
            else {
                if (!showUnavailableGuard) {
                    showUnavailable = FEHashUpper("GimmeMyTriButtonBack");
                    showUnavailableGuard = 1;
                }
                QueueMessage(showUnavailable);
                return 0;
            }
        }
        if (result == 1 || result == 2) {
            if (g_Shell.inMultiplayer || g_Shell.inCoop) {
                engine->QueueMessage(FEHashUpper("Game Save Successful MP"), 0, package, (FEObject *)-3, 0);
                engine->QueueMessage(FEHashUpper("Split Screen Continue"), 0, 0, (FEObject *)-2, 0);
            } else if (g_Shell.unknown_18c0)
                engine->QueuePackageSwitch("OnlineLauncher.fng", package);
            else
                engine->QueueMessage(FEHashUpper("Game Save Successful"), 0, package, (FEObject *)-3, 0);
            if (g_PauseScreen.inMenu) {
                if (g_GameSettings.GetProfile(player)->device == 0xbad || result == 2)
                    g_GameSettings.RestoreSlotBackup();
                else
                    g_GameSettings.InvalidateSlotBackup();
            }
            g_Shell.savedProfilesCRC = g_GameSettings.GetProfilesCRCValue();
            if (g_GameFlow.levelEnding) {
                g_GameSettings.SetNextMissionAndLevel(g_GameSettings.nextMission, g_GameSettings.nextLevel, 0);
                g_PauseScreen.unknown_4 = 0;
            }
            if (g_PauseScreen.inMenu) {
                g_GameSettings.RememberProfileDevices();
                g_PauseScreen.inMenu = 0;
            }
        } else {
            if (!showFailedGuard) {
                showFailed = FEHashUpper("GimmeMyTriButtonBack");
                showFailedGuard = 1;
            }
            QueueMessage(showFailed);
            if (g_PauseScreen.inMenu)
                g_GameSettings.RestoreProfileDevices();
        }
    } else if (event == FEHashUpper("Game Load Saved Game")) {
        // This path performs the hash lookup and returns.
    }
    return 0;
}
#endif
