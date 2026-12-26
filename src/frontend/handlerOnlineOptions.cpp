// AI-assisted GR8E69 reconstruction. See docs/research/frontend-online-menus.md.
// AI-assisted GR8E69 reconstruction; see docs/research/frontend-screens.md.
#include "FEString.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "PackageHandlers.h"
#include "GameSettings.h"
#include <string.h>
#include <stdio.h>
#include "Shell.h"

HandlerOnlineOptions::HandlerOnlineOptions() {
    char name[64];
    for (int i = 0; i < 15; i++) {
        sprintf(name, "AmericanA%d", i + 1);
        americanHashes[i] = FEHashUpper(name);
        sprintf(name, "JapaneseA%d", i + 1);
        japaneseHashes[i] = FEHashUpper(name);
    }
}


int HandlerOnlineOptions::HandleEvent(unsigned int event, FEObject *object, unsigned long) {
    static unsigned long sSETUP = FEHashUpper("Setup Menu");
    static unsigned long sSETUPKEYBOARD = FEHashUpper("Setup Keyboard");
    static unsigned long sKEYBOARDDONE = FEHashUpper("Keyboard Done");
    static unsigned long sCONFIRM = FEHashUpper("Confirm Options");
    static unsigned long sREVERT = FEHashUpper("Revert Options");
    static unsigned long sRIGHT = FEHashUpper("Pad_Right");
    static unsigned long sLEFT = FEHashUpper("Pad_Left");
    static unsigned long sPRIMARY = FEHashUpper("Primary button group");
    static unsigned long sALTERNATE = FEHashUpper("Secondary button group");
    static unsigned long sPRIMARYGROUP = FEHashUpper("Mug Shots Group 0");
    static unsigned long sALTERNATEGROUP = FEHashUpper("Mug Shots Group 1");
    if (event == sSETUP) {
        primary = g_GameSettings.GetProfile(0)->unknown_c4e1;
        alternate = g_GameSettings.GetProfile(0)->unknown_c4e2;
        if (!g_GameSettings.GetProfile(0)->names[0][0]) {
            char *name = g_GameSettings.GetProfile(0)->names[0];
            strcpy(name, g_GameSettings.GetNameFromSettings(0));
        }
    } else if (event == sCONFIRM) {
        g_GameSettings.GetProfile(0)->unknown_c4e1 = primary;
        g_GameSettings.GetProfile(0)->unknown_c4e2 = alternate;
    } else if (event == sRIGHT) {
        g_Shell.PlayShellSound((EShellSoundType)1);
        if (object->hash == sPRIMARY)
            primary = FindNextUnlockedSkin(primary, 1, 0, 30);
        else if (object->hash == sALTERNATE) {
            char first = primary < 15 ? 15 : 0;
            char end = primary >= 15 ? 14 : 29;
            alternate = FindNextUnlockedSkin(alternate, 1, first, end);
        }
    } else if (event == sLEFT) {
        g_Shell.PlayShellSound((EShellSoundType)1);
        if (object->hash == sPRIMARY)
            primary = FindNextUnlockedSkin(primary, -1, 0, 30);
        else if (object->hash == sALTERNATE) {
            char first = primary < 15 ? 15 : 0;
            char end = primary < 15 ? 29 : 14;
            alternate = FindNextUnlockedSkin(alternate, -1, first, end);
        }
    } else if (event == sSETUPKEYBOARD) {
        g_Shell.SetKeyboardString(g_GameSettings.GetProfile(0)->names[0]);
        g_Shell.keyboardAllowsEmpty = 0;
    } else if (event != sREVERT && event == sKEYBOARDDONE) {
        char *name = g_GameSettings.GetProfile(0)->names[0];
        ShellManager *manager = &g_Shell;
        strncpy(name, manager->keyboardString, 17);
    }

    if (primary < 15) {
        SetGroupShowOnly(sPRIMARYGROUP, americanHashes[primary]);
        if (alternate < 15) {
            alternate += 15;
            if (!IsSkinUnlocked(alternate)) {
                char first = primary < 15 ? 15 : 0;
                char end = primary < 15 ? 29 : 14;
                alternate = FindNextUnlockedSkin(alternate, 1, first, end);
            }
        }
    } else {
        SetGroupShowOnly(sPRIMARYGROUP, japaneseHashes[primary - 15]);
        if (alternate >= 15) {
            alternate -= 15;
            if (!IsSkinUnlocked(alternate)) {
                char first = primary < 15 ? 15 : 0;
                char end = primary < 15 ? 29 : 14;
                alternate = FindNextUnlockedSkin(alternate, 1, first, end);
            }
        }
    }
    if (alternate < 15)
        SetGroupShowOnly(sALTERNATEGROUP, americanHashes[alternate]);
    else
        SetGroupShowOnly(sALTERNATEGROUP, japaneseHashes[alternate - 15]);
    FEPackage *menu = package;
    SetObjectString(menu, "Online Name String", g_GameSettings.GetProfile(0)->names[0]);
    return 0;
}

// Twelve-byte records in this file's private skinLock table; member names inferred.
struct FESkinLockEntry { int cheat, skin, team; };
static FESkinLockEntry skinLock[] = {
    {12, 14, 0}, {13, 5, 0}, {14, 3, 0}, {15, 12, 0}, {16, 6, 1}, {18, 9, 0}, {19, 8, 0}, {20, 1, 1}, {31, 2, 0}
};
static int NumLockSkins = 9;
int HandlerOnlineOptions::IsSkinUnlocked(int skin) {
    int team = 0;
    if (skin > 14) {
        team = 1;
        skin -= 15;
    }
    int unlocked = 1;
    for (int i = 0; i < NumLockSkins; ++i) {
        if (skinLock[i].skin == skin && skinLock[i].team == team) {
            unlocked = g_GameSettings.HasCheat(skinLock[i].cheat);
            break;
        }
    }
    return unlocked;
}

char HandlerOnlineOptions::FindNextUnlockedSkin(char skin, char step, char first, char end) {
    int unlocked = 0;
    do {
        skin += step;
        if (skin >= end) {
            skin = first;
        } else if (skin < first) {
            skin = end - 1;
        }
        if (IsSkinUnlocked(skin)) {
            unlocked = 1;
        }
    } while (!unlocked);
    return skin;
}
