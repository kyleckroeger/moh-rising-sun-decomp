// AI-assisted GR8E69 reconstruction. See docs/research/frontend-online-menus.md.
// HandlerNameEntry, the name entry screen: its buffer; see docs/Frontend.md.
#include "FEString.h"
#include "profile.h"
#include <map>
#include "FESimpleImage.h"
#include "PackageHandlers.h"
#include "GameSettings.h"
#include "Shell.h"
#include <stdio.h>
#include <string.h>

int HandlerNameEntry::Init(const char *) {
    switch (package->controlMask) {
    case 1: SetObjectListIndex("Player", 1); break;
    case 2: SetObjectListIndex("Player", 2); break;
    case 4: SetObjectListIndex("Player", 3); break;
    case 8: SetObjectListIndex("Player", 4); break;
    }
    return 0;
}

int HandlerNameEntry::HandleEvent(unsigned int event, FEObject *object, unsigned long value) {
    HandlerProfileSelect::InKeyboard();
    HandlerMPProfile::InKeyboard();
    if (event == FEHashUpper("Text Entry Done")) {
        char *name = text;
        if (strlen(name)) {
            g_Shell.PlayShellSound((EShellSoundType)16);
            ShellManager *manager = &g_Shell;
            if (manager->inMultiplayer || manager->inCoop) {
                int player = package->controlMask;
                if (manager->inCoop) {
                    player = !shell->IsCoopOnTop(player);
                } else if (manager->inMultiplayer) {
                    unsigned char players = manager->coopJoinBits;
                    int slot = 0;
                    int i = 0;
                    for (i = 0; i < 4; ++i) {
                        if (players & (1 << i)) {
                            int bit = 1 << i;
                            if (player & bit) {
                                player = slot;
                                break;
                            }
                            ++slot;
                        }
                    }
                }
                g_GameSettings.GetProfile(player)->TotalReset();
                g_GameSettings.CopyNameIntoSettings(text, player);
                g_GameSettings.InitializeFinishedLevelData(player);
                g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[player]].saveNamed = 1;
                engine->QueueMessage(FEHashUpper("Save New Profile"), 0, package, (FEObject *)-3, 0);
            } else {
                if (strcmp(package->name, "SaveProfileKeyboard.fng")) {
                    g_GameSettings.PerformTotalReset(name);
                    sprintf(g_GameSettings.GetProfile(0)->names[0], name);
                } else {
                    strncpy(g_GameSettings.GetProfile(0)->name, name, 9);
                    if (!strcmp(g_GameSettings.GetProfile(0)->names[0], "DEFAULT"))
                        sprintf(g_GameSettings.GetProfile(0)->names[0], name);
                }
                g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].saveNamed = 1;
                engine->QueueMessage(FEHashUpper("Save New Profile"), 0, package, (FEObject *)-3, 0);
            }
        } else {
            g_Shell.PlayShellSound((EShellSoundType)5);
        }
    } else if (event == FEHashUpper("MPKeyboard Back")) {
        engine->QueueMessage(FEHashUpper("MPKeyboard Close"), 0, 0, (FEObject *)-2, 0);
        engine->QueueMessage(FEHashUpper("Split Screen Init"), 0, 0, (FEObject *)-2, 0);
    } else if (event == FEHashUpper("Text Entry Setup")) {
        int number;
        if (shell->inMultiplayer) {
            unsigned char player = (unsigned int)package->controlMask >> 1;
            if (player == 4) player = 3;
            unsigned char port = g_inputMgr.GetPortNum(player);
            if (port == 4) port = 1;
            number = port + 1;
        } else if (shell->inCoop) {
            number = shell->IsCoopOnTop(package->controlMask) ? 1 : 2;
        } else number = 1;
        char label[32];
        sprintf(label, "PLAYER%d_CAPS", number);
        char *key = label;
        int language = GetCurrentLanguage();
        FEWideString *localized = g_Shell.localizer->GetString(key, language);
        sprintf(text, "%s", localized->Convert(label));
        cursor = 0;
    }
    HandleSaveGameEvent(event, object);
    HandlerVirtualKeyboard::HandleEvent(event, object, value);
    return 0;
}

char *HandlerNameEntry::GetMyString() { return text; }
int HandlerNameEntry::GetStringLength() { return 9; }
