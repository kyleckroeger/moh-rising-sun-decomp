// AI-assisted GR8E69 reconstruction. See docs/research/frontend-online-menus.md.
#include "PackageHandlers.h"
#include "GameSettings.h"
#include <string.h>
#include <stdio.h>
HandlerOnlineOptions::HandlerOnlineOptions() {
    char name[64];
    for (int i = 0; i < 15; i++) {
        sprintf(name, "AmericanA%d", i + 1);
        americanHashes[i] = FEHashUpper(name);
        sprintf(name, "JapaneseA%d", i + 1);
        japaneseHashes[i] = FEHashUpper(name);
    }
}

extern unsigned long sSETUP asm("sSETUP.3285");
extern int sSETUPGuard asm("_.tmp_0.3286");
extern unsigned long sSETUPKEYBOARD asm("sSETUPKEYBOARD.3287");
extern int sSETUPKEYBOARDGuard asm("_.tmp_1.3288");
extern unsigned long sKEYBOARDDONE asm("sKEYBOARDDONE.3289");
extern int sKEYBOARDDONEGuard asm("_.tmp_2.3290");
extern unsigned long sCONFIRM asm("sCONFIRM.3291");
extern int sCONFIRMGuard asm("_.tmp_3.3292");
extern unsigned long sREVERT asm("sREVERT.3293");
extern int sREVERTGuard asm("_.tmp_4.3294");
extern unsigned long sRIGHT asm("sRIGHT.3295");
extern int sRIGHTGuard asm("_.tmp_5.3296");
extern unsigned long sLEFT asm("sLEFT.3297");
extern int sLEFTGuard asm("_.tmp_6.3298");
extern unsigned long sPRIMARY asm("sPRIMARY.3299");
extern int sPRIMARYGuard asm("_.tmp_7.3300");
extern unsigned long sALTERNATE asm("sALTERNATE.3301");
extern int sALTERNATEGuard asm("_.tmp_8.3302");
extern unsigned long sPRIMARYGROUP asm("sPRIMARYGROUP.3303");
extern int sPRIMARYGROUPGuard asm("_.tmp_9.3304");
extern unsigned long sALTERNATEGROUP asm("sALTERNATEGROUP.3305");
extern int sALTERNATEGROUPGuard asm("_.tmp_10.3306");

int HandlerOnlineOptions::HandleEvent(unsigned int event, FEObject *object, unsigned long) {
    if (!sSETUPGuard) {
        unsigned long id = FEHashUpper("Setup Menu");
        sSETUP = id;
        sSETUPGuard = 1;
    }
    if (!sSETUPKEYBOARDGuard) {
        sSETUPKEYBOARD = FEHashUpper("Setup Keyboard");
        sSETUPKEYBOARDGuard = 1;
    }
    if (!sKEYBOARDDONEGuard) {
        sKEYBOARDDONE = FEHashUpper("Keyboard Done");
        sKEYBOARDDONEGuard = 1;
    }
    if (!sCONFIRMGuard) {
        sCONFIRM = FEHashUpper("Confirm Options");
        sCONFIRMGuard = 1;
    }
    if (!sREVERTGuard) {
        sREVERT = FEHashUpper("Revert Options");
        sREVERTGuard = 1;
    }
    if (!sRIGHTGuard) {
        sRIGHT = FEHashUpper("Pad_Right");
        sRIGHTGuard = 1;
    }
    if (!sLEFTGuard) {
        sLEFT = FEHashUpper("Pad_Left");
        sLEFTGuard = 1;
    }
    if (!sPRIMARYGuard) {
        sPRIMARY = FEHashUpper("Primary button group");
        sPRIMARYGuard = 1;
    }
    if (!sALTERNATEGuard) {
        sALTERNATE = FEHashUpper("Secondary button group");
        sALTERNATEGuard = 1;
    }
    if (!sPRIMARYGROUPGuard) {
        unsigned long id = FEHashUpper("Mug Shots Group 0");
        sPRIMARYGROUP = id;
        sPRIMARYGROUPGuard = 1;
    }
    if (!sALTERNATEGROUPGuard) {
        unsigned long id = FEHashUpper("Mug Shots Group 1");
        sALTERNATEGROUP = id;
        sALTERNATEGROUPGuard = 1;
    }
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
