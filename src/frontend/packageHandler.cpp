// packageHandler.cpp: what the shell screens' handlers share.
// See docs/Frontend.md, docs/research/handler-sounds.md, docs/research/handler-movies.md, docs/research/frontend-screens.md and
// docs/research/frontend-mp-options.md.
#include "FEString.h"
#include "FEGroup.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "FEImage.h"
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
#include <stdio.h>

void DebugMsg(const char *, ...);
extern "C" int strcasecmp(const char *, const char *);
extern CardHandle g_hMemoryCard;
extern int g_bCoopMultiplayer;

PackageHandler::~PackageHandler() {}

int PackageHandler::Init(const char *packageName) {
    strcpy(name, packageName);
    return 0;
}

int PackageHandler::HandleSoundEvent(unsigned int event, FEObject *) {
    static unsigned long sTypewriterPressed = FEHashUpper("TypeKey");
    static unsigned long sTypewriterBack = FEHashUpper("TypeKeyBack");
    static unsigned long sTypewriterDone = FEHashUpper("TypeKeyEnd");
    static unsigned long sToggleOff = FEHashUpper("ToggleOff");
    static unsigned long sToggleOn = FEHashUpper("ToggleOn");
    static unsigned long sProjectorOn = FEHashUpper("ProjectorOn");
    static unsigned long sProjectorScreenUp = FEHashUpper("ProjectorScreenUp");
    static unsigned long sCodeAccept = FEHashUpper("CodeAccept");
    static unsigned long sCodeReject = FEHashUpper("CodeReject");
    static unsigned long sSliderUp = FEHashUpper("SliderUp");
    static unsigned long sSliderDown = FEHashUpper("SliderDown");
    static unsigned long sPaperPU = FEHashUpper("PaperPU");
    static unsigned long sDrumBack = FEHashUpper("DrumBack");
    static unsigned long sDrumMvmt = FEHashUpper("DrumMvmt");
    static unsigned long sDrumSelect = FEHashUpper("DrumSelect");
    static unsigned long sCheckbox = FEHashUpper("Checkbox");
    static unsigned long sPaperPULarge = FEHashUpper("PaperPULarge");
    static unsigned long sButtonHighlighted = FEHashUpper("Button_Highlight");
    static unsigned long sButtonPressed = FEHashUpper("Button_Pressed");
    static unsigned long sButtonAccept = FEHashUpper("Button_Accept");
    static unsigned long sPadBack = FEHashUpper("Pad_Back");

    if (event == sTypewriterPressed)
        g_Shell.PlayShellSound((EShellSoundType)14);
    else if (event == sTypewriterBack)
        g_Shell.PlayShellSound((EShellSoundType)15);
    else if (event == sTypewriterDone)
        g_Shell.PlayShellSound((EShellSoundType)16);
    else if (event == sToggleOff)
        g_Shell.PlayShellSound((EShellSoundType)0);
    else if (event == sToggleOn)
        g_Shell.PlayShellSound((EShellSoundType)1);
    else if (event == sProjectorOn)
        g_Shell.PlayShellSound((EShellSoundType)2);
    else if (event == sProjectorScreenUp)
        g_Shell.PlayShellSound((EShellSoundType)3);
    else if (event == sCodeAccept)
        g_Shell.PlayShellSound((EShellSoundType)4);
    else if (event == sCodeReject)
        g_Shell.PlayShellSound((EShellSoundType)5);
    else if (event == sSliderUp)
        g_Shell.PlayShellSound((EShellSoundType)6);
    else if (event == sSliderDown)
        g_Shell.PlayShellSound((EShellSoundType)7);
    else if (event == sPaperPU)
        g_Shell.PlayShellSound((EShellSoundType)8);
    else if (event == sDrumBack || event == sPadBack)
        g_Shell.PlayShellSound((EShellSoundType)9);
    else if (event == sDrumMvmt || event == sButtonHighlighted)
        g_Shell.PlayShellSound((EShellSoundType)10);
    else if (event == sDrumSelect || event == sButtonPressed || event == sButtonAccept)
        g_Shell.PlayShellSound((EShellSoundType)11);
    else if (event == sCheckbox)
        g_Shell.PlayShellSound((EShellSoundType)12);
    else if (event == sPaperPULarge)
        g_Shell.PlayShellSound((EShellSoundType)13);
    return 0;
}

void PackageHandler::SetObjectString(FEPackage *package, const char *name, const char *value) {
    FEString *object = (FEString *)package->FindObjectByName(name);
    if (!object) DebugMsg("Unmatched Feng object:%s", name);
    else {
        object->text = value;
        object->flags |= 0x400000;
    }
}

void PackageHandler::SetObjectString(FEPackage *package, const char *name, FEWideString *value) {
    FEString *object = (FEString *)package->FindObjectByName(name);
    if (!object) DebugMsg("Unmatched Feng object:%s", name);
    else {
        object->text = value->text;
        object->flags |= 0x400000;
    }
}

void PackageHandler::SetObjectString(FEPackage *package, const char *name, const wchar_t *value) {
    FEString *object = (FEString *)package->FindObjectByName(name);
    if (!object) DebugMsg("Unmatched Feng object:%s", name);
    else {
        object->text = (const short *)value;
        object->flags |= 0x400000;
    }
}

void PackageHandler::EnableButton(FEObject *object) { ((FEString *)object)->flags &= ~0x04000000; }
void PackageHandler::DisableButton(FEObject *object) { ((FEString *)object)->flags |= 0x04000000; }
void PackageHandler::EnableButton(FEPackage *package, const char *name) {
    FEObject *object = package->FindObjectByName(name);
    if (!object) DebugMsg("Unmatched Feng object:%s", name);
    else EnableButton(object);
}
void PackageHandler::DisableButton(FEPackage *package, const char *name) {
    FEObject *object = package->FindObjectByName(name);
    if (!object) DebugMsg("Unmatched Feng object:%s", name);
    else DisableButton(object);
}

// Stand-in for a function the original linker dropped: the pool holds this message before the ones the hash overloads of
// EnableButton and DisableButton print. Which lookup failed is unknown.
void RemovedLookup() { DebugMsg("Hash lookup failed."); }

void PackageHandler::EnableButton(FEPackage *package, unsigned long hash) {
    FEObject *object = package->FindObjectByHash(hash);
    if (!object) DebugMsg("Unmatched Feng object:%d", hash);
    else EnableButton(object);
}
void PackageHandler::DisableButton(FEPackage *package, unsigned long hash) {
    FEObject *object = package->FindObjectByHash(hash);
    if (!object) DebugMsg("Unmatched Feng object:%d", hash);
    else DisableButton(object);
}

int PackageHandler::SetObjectListIndex(char *prefix, unsigned int index) {
    char name[64];
    sprintf(name, "%s%d", prefix, index);
    int i = 1;
    if (!package->FindObjectByName(name)) return -1;
    do {
        sprintf(name, "%s%d", prefix, i);
        if (SetScript(package, name, "Hide")) break;
        ++i;
    } while (true);
    sprintf(name, "%s%d", prefix, index);
    SetScript(package, name, "Show");
    return 0;
}

int PackageHandler::SetNextObjectListIndex(char *prefix) {
    char name[64];
    int i;
    for (i = 1; ; ++i) {
        sprintf(name, "%s%d", prefix, i);
        FEObject *object = package->FindObjectByName(name);
        if (object && object->currentScript && !strcasecmp(object->currentScript->name, "Show")) {
            SetScript(package, name, "Hide");
            break;
        }
    }
    sprintf(name, "%s%d", prefix, i + 1);
    if (SetScript(package, name, "Show")) {
        sprintf(name, "%s%d", prefix, 1);
        SetScript(package, name, "Show");
    }
    return 0;
}

int PackageHandler::SetPrevObjectListIndex(char *prefix) {
    char name[64];
    int i;
    for (i = 1; ; ++i) {
        sprintf(name, "%s%d", prefix, i);
        FEObject *object = package->FindObjectByName(name);
        if (object && object->currentScript && !strcasecmp(object->currentScript->name, "Show")) {
            SetScript(package, name, "Hide");
            break;
        }
    }
    sprintf(name, "%s%d", prefix, i - 1);
    if (SetScript(package, name, "Show")) {
        i = 1;
        do {
            sprintf(name, "%s%d", prefix, i);
            if (!package->FindObjectByName(name)) break;
            ++i;
        } while (true);
        sprintf(name, "%s%d", prefix, i - 1);
        SetScript(package, name, "Show");
    }
    return 0;
}

int PackageHandler::GetObjectListIndex(char *prefix) {
    char name[64];
    int i = 1;
    do {
        sprintf(name, "%s%d", prefix, i);
        FEObject *object = package->FindObjectByName(name);
        if (object && object->currentScript && !strcasecmp(object->currentScript->name, "Show")) break;
        ++i;
    } while (true);
    return i;
}

int PackageHandler::SetScript(FEPackage *package, const char *name, const char *script) {
    FEString *object = (FEString *)package->FindObjectByName(name);
    if (!object) return -1;
    FEScript *found = object->FindScript(FEHashUpper(script));
    if (!found) return -2;
    object->SetCurrentScript(found);
    object->flags |= 0x00400000;
    return 0;
}
int PackageHandler::SetScript(FEPackage *package, unsigned long hash, const char *script) {
    FEString *object = (FEString *)package->FindObjectByHash(hash);
    if (!object) return -1;
    FEScript *found = object->FindScript(FEHashUpper(script));
    if (!found) return -2;
    object->SetCurrentScript(found);
    object->flags |= 0x00400000;
    return 0;
}

// Keep the original dispatch groups. A match in levels 1 or 2 skips
// directly to level 3. Later levels are each checked independently.
int PackageHandler::HandleMovieEvent(unsigned int event, FEObject *) {
    if (event == FEHashUpper("Play L1 Letter"))
        g_Shell.PlayMovie((EMovieType)3, 1, true);
    else if (event == FEHashUpper("Play L1 Veteran"))
        g_Shell.PlayMovie((EMovieType)1, 1, true);
    else if (event == FEHashUpper("Play L1 Anim"))
        g_Shell.PlayMovie((EMovieType)2, 1, true);
    else if (event == FEHashUpper("Play L1 Historical"))
        g_Shell.PlayMovie((EMovieType)0, 1, true);
    else if (event == FEHashUpper("Play L2 Letter"))
        g_Shell.PlayMovie((EMovieType)3, 2, true);
    else if (event == FEHashUpper("Play L2 Veteran"))
        g_Shell.PlayMovie((EMovieType)1, 2, true);
    else if (event == FEHashUpper("Play L2 Anim"))
        g_Shell.PlayMovie((EMovieType)2, 2, true);
    else if (event == FEHashUpper("Play L2 Historical"))
        g_Shell.PlayMovie((EMovieType)0, 2, true);

    if (event == FEHashUpper("Play L3 Letter"))
        g_Shell.PlayMovie((EMovieType)3, 3, true);
    else if (event == FEHashUpper("Play L3 Veteran"))
        g_Shell.PlayMovie((EMovieType)1, 3, true);
    else if (event == FEHashUpper("Play L3 Anim"))
        g_Shell.PlayMovie((EMovieType)2, 3, true);
    else if (event == FEHashUpper("Play L3 Historical"))
        g_Shell.PlayMovie((EMovieType)0, 3, true);

    if (event == FEHashUpper("Play L4 Letter"))
        g_Shell.PlayMovie((EMovieType)3, 4, true);
    else if (event == FEHashUpper("Play L4 Veteran"))
        g_Shell.PlayMovie((EMovieType)1, 4, true);
    else if (event == FEHashUpper("Play L4 Anim"))
        g_Shell.PlayMovie((EMovieType)2, 4, true);
    else if (event == FEHashUpper("Play L4 Historical"))
        g_Shell.PlayMovie((EMovieType)0, 4, true);

    if (event == FEHashUpper("Play L5 Letter"))
        g_Shell.PlayMovie((EMovieType)3, 5, true);
    else if (event == FEHashUpper("Play L5 Veteran"))
        g_Shell.PlayMovie((EMovieType)1, 5, true);
    else if (event == FEHashUpper("Play L5 Anim"))
        g_Shell.PlayMovie((EMovieType)2, 5, true);
    else if (event == FEHashUpper("Play L5 Historical"))
        g_Shell.PlayMovie((EMovieType)0, 5, true);

    if (event == FEHashUpper("Play L6 Letter"))
        g_Shell.PlayMovie((EMovieType)3, 6, true);
    else if (event == FEHashUpper("Play L6 Veteran"))
        g_Shell.PlayMovie((EMovieType)1, 6, true);
    else if (event == FEHashUpper("Play L6 Anim"))
        g_Shell.PlayMovie((EMovieType)2, 6, true);
    else if (event == FEHashUpper("Play L6 Historical"))
        g_Shell.PlayMovie((EMovieType)0, 6, true);

    if (event == FEHashUpper("Play L7 Letter"))
        g_Shell.PlayMovie((EMovieType)3, 7, true);
    else if (event == FEHashUpper("Play L7 Veteran"))
        g_Shell.PlayMovie((EMovieType)1, 7, true);
    else if (event == FEHashUpper("Play L7 Anim"))
        g_Shell.PlayMovie((EMovieType)2, 7, true);
    else if (event == FEHashUpper("Play L7 Historical"))
        g_Shell.PlayMovie((EMovieType)0, 7, true);

    if (event == FEHashUpper("Play L8 Letter"))
        g_Shell.PlayMovie((EMovieType)3, 8, true);
    else if (event == FEHashUpper("Play L8 Veteran"))
        g_Shell.PlayMovie((EMovieType)1, 8, true);
    else if (event == FEHashUpper("Play L8 Anim"))
        g_Shell.PlayMovie((EMovieType)2, 8, true);
    else if (event == FEHashUpper("Play L8 Historical"))
        g_Shell.PlayMovie((EMovieType)0, 8, true);

    if (event == FEHashUpper("Play L9 Letter"))
        g_Shell.PlayMovie((EMovieType)3, 9, true);
    else if (event == FEHashUpper("Play L9 Veteran"))
        g_Shell.PlayMovie((EMovieType)1, 9, true);
    else if (event == FEHashUpper("Play L9 Anim"))
        g_Shell.PlayMovie((EMovieType)2, 9, true);
    else if (event == FEHashUpper("Play L9 Historical"))
        g_Shell.PlayMovie((EMovieType)0, 9, true);

    if (event == FEHashUpper("Play L10 Letter"))
        g_Shell.PlayMovie((EMovieType)3, 10, true);
    else if (event == FEHashUpper("Play L10 Veteran"))
        g_Shell.PlayMovie((EMovieType)1, 10, true);
    else if (event == FEHashUpper("Play L10 Anim"))
        g_Shell.PlayMovie((EMovieType)2, 10, true);
    else if (event == FEHashUpper("Play L10 Historical"))
        g_Shell.PlayMovie((EMovieType)0, 10, true);
    else if (event == FEHashUpper("Play Demo Movie")) {
        // This handler consumes the demo event without starting playback.
    } else if (event == FEHashUpper("Play Credits Movie"))
        g_Shell.PlayMovie(&g_Shell.movies.credits, true);
    return 0;
}

// Stand-in for a function the original linker dropped: the pool holds these eleven names between HandleMovieEvent's and
// HandleCoopLevelStartEvent's, and the latter tests its own eleven this way. What it did with the level is a guess.
int RemovedHandleLevelStartEvent(unsigned int event) {
    int level = 0;
    if (event == FEHashUpper("Select Level 01")) level = 1;
    else if (event == FEHashUpper("Select Level 02")) level = 2;
    else if (event == FEHashUpper("Select Level 03")) level = 3;
    else if (event == FEHashUpper("Select Level 04")) level = 4;
    else if (event == FEHashUpper("Select Level 05")) level = 5;
    else if (event == FEHashUpper("Select Level 06")) level = 6;
    else if (event == FEHashUpper("Select Level 07")) level = 7;
    else if (event == FEHashUpper("Select Level 08")) level = 8;
    else if (event == FEHashUpper("Select Level 09")) level = 9;
    else if (event == FEHashUpper("Select Level 10")) level = 10;
    else if (event == FEHashUpper("Select Level 11")) level = 11;
    return level;
}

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
        g_GameSettings.profile->mpSetup.mission = 5;
        g_GameSettings.profile->mpSetup.playerCount = 2;
        g_GameFlow.startingMP = 1;
    }
    return 0;
}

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
                static unsigned long uSHOW = FEHashUpper("GimmeMyTriButtonBack");
                QueueMessage(uSHOW);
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
            static unsigned long uSHOW = FEHashUpper("GimmeMyTriButtonBack");
            QueueMessage(uSHOW);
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

int PackageHandler::SetGroupShowOnly(FEGroup *group, unsigned long hash) {
    static unsigned long sSHOW = FEHashUpper("Show");
    static unsigned long sHIDE = FEHashUpper("Hide");
    for (FEObject *child = (FEObject *)group->childList.head; child; child = (FEObject *)child->next) {
        if (child->hash == hash) child->SetScript(sSHOW, false);
        else child->SetScript(sHIDE, false);
    }
    return 0;
}

int PackageHandler::SetGroupShowOnly(FEGroup *group, const char *name) { return SetGroupShowOnly(group, FEHashUpper(name)); }
int PackageHandler::SetGroupShowOnly(unsigned long groupHash, unsigned long hash) {
    FEGroup *group = (FEGroup *)package->FindObjectByHash(groupHash);
    int result;
    if (group) result = SetGroupShowOnly(group, hash);
    else result = -3;
    return result;
}
void PackageHandler::QueueMessage(unsigned int message) { engine->QueueMessage(message, 0, package, (FEObject *)0xfffffffd, 0); }
void PackageHandler::HandleTick() {}
