// packageHandler.cpp's co-op level, query and save events, and the profile names. See packageHandler.cpp
// for why the file is in parts, and docs/research/frontend-mp-options.md.
#include "FEString.h"
#include "FEGroup.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "FEImage.h"
#include <stdio.h>
#include <string.h>
#include "FEngine.h"
#include "FEScript.h"
#include "ShellManager.h"
#include "PackageHandlers.h"
#include "GameSettings.h"
#include "GameSettingsViews.h"
#include "Shell.h"
#include "QuickMemcardScan.h"
#include "CardHandle.h"
#include "MemoryCardDevice.h"

int PackageHandler::HandleCoopLevelStartEvent(unsigned int event, FEObject *) {
    int level = 0;
    if (event == FEHashUpper("Select Coop Level 01")) level = 1;
    else if (event == FEHashUpper("Select Coop Level 02")) level = 2;
    else if (event == FEHashUpper("Select Coop Level 03")) level = 3;
    else if (event == FEHashUpper("Select Coop Level 04")) level = 4;
    else if (event == FEHashUpper("Select Coop Level 05")) level = 5;
    else if (event == FEHashUpper("Select Coop Level 06")) level = 6;
    else if (event == FEHashUpper("Select Coop Level 07")) level = 7;
    else if (event == FEHashUpper("Select Coop Level 08")) level = 8;
    else if (event == FEHashUpper("Select Coop Level 09")) level = 9;
    else if (event == FEHashUpper("Select Coop Level 10")) level = 10;
    else if (event == FEHashUpper("Select Coop Level 11")) level = 11;
    if (level) {
        g_GameSettings.SetNextMissionAndLevel(5, level, 0);
        MPSetup()->flags &= ~0x40000000;
        MPSetup()->flags |= 0x08000000;
        g_GameSettings.profile->unknown_3201c[2] = 5;
        g_GameSettings.profile->unknown_3201c[0] = 2;
        g_GameFlow.startingMP = 1;
    }
    return 0;
}

extern CardHandle g_hMemoryCard;

int PackageHandler::HandleFEngQueries(unsigned int event, FEObject *) {
    if (event == FEHashUpper("Query Game Profiles Exist")) {
        QuickMemcardScan scan;
        g_Shell.profilesFound = 0;
        g_hMemoryCard->ScanVisibly(scan, -1);
        if (g_Shell.profilesFound)
            engine->QueueMessage(FEHashUpper("Game Profiles Exist"), 0, package, (FEObject *)-3, 0);
        else
            engine->QueueMessage(FEHashUpper("Game No Profiles"), 0, package, (FEObject *)-3, 0);
    } else if (event == FEHashUpper("Query Game Online Capable"))
        engine->QueueMessage(FEHashUpper("Game Not Online Capable"), 0, package, (FEObject *)-3, 0);
    else if (event == FEHashUpper("Query Special Features Exist"))
        engine->QueueMessage(FEHashUpper("Game No Special Features"), 0, package, (FEObject *)-3, 0);
    else if (event == FEHashUpper("Game Query Console Type"))
        engine->QueueMessage(FEHashUpper("Game GC"), 0, package, (FEObject *)-3, 0);
    return 0;
}

extern int g_bCoopMultiplayer;

// Two function statics and their guards. The guards' names count the file's statics before them, which are in
// packageHandler.cpp, so this part names the storage instead of declaring it.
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

void QuickMemcardScan::Execute(const char *, unsigned int) {
    g_Shell.profilesFound = 1;
}

int PackageHandler::GetCurrentLanguage() { return 0; }
void PackageHandler::SetProfileNameOnScreen(int player) {
    SetObjectString(package, "Profile Name text", g_GameSettings.GetNameFromSettings(player));
}
void PackageHandler::Set2ProfileNamesOnScreen() {
    SetObjectString(package, "Profile Name text", g_GameSettings.GetNameFromSettings(0));
    SetObjectString(package, "Profile2 Name text", g_GameSettings.GetNameFromSettings(1));
}
int PackageHandler::SetGroupString(FEGroup *group, const char *name, char *text) {
    int result;
    FEString *object = (FEString *)group->FindChild(name);
    if (object) {
        object->text = text;
        object->flags |= 0x00400000;
        result = 0;
    } else result = -3;
    return result;
}
int PackageHandler::SetGroupString(unsigned int groupHash, unsigned int hash, FEWideString *text) {
    FEString *object;
    FEString *group = (FEString *)package->FindObjectByHash(groupHash);
    if (!group || group->type != 5 || (object = (FEString *)((FEGroup *)group)->FindChild(hash)) == 0 || object->type != 2) return -1;
    object->text = text->text;
    object->flags |= 0x00400000;
    return 0;
}
int PackageHandler::SetGroupString(unsigned int groupHash, unsigned int hash, const char *text) {
    FEString *object;
    FEString *group = (FEString *)package->FindObjectByHash(groupHash);
    if (!group || group->type != 5 || (object = (FEString *)((FEGroup *)group)->FindChild(hash)) == 0 || object->type != 2 || !text) return -1;
    object->text = text;
    object->flags |= 0x00400000;
    return 0;
}
