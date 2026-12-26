// AI-assisted reconstruction from GR8E69; see docs/research/frontend-popup-list.md.
// HandlerBonusOptions, the bonus screen: cheat accessors; see docs/Frontend.md.
#include "FEString.h"
#include "profile.h"
#include <map>
#include "FESimpleImage.h"
#include "PackageHandlers.h"
#include "GameSettings.h"
#include <stdio.h>

HandlerBonusOptions::HandlerBonusOptions() {
    char name[64];
    for (int i = 0; i < 12; i++) {
        sprintf(name, "bonus%.2d text", i + 1);
        textHashes[i] = FEHashUpper(name);
    }
}

int HandlerBonusOptions::HandleEvent(unsigned int event, FEObject *object, unsigned long) {
    char name[64];
    if (event == FEHashUpper("Setup Menu")) {
        printf("setting up menu\n");
        if (g_Shell.inCoop || (g_GameFlow.levelIsShell && !g_GameSettings.WasLastGameSinglePlayer()))
            SetObjectString(package, "Profile Name text", g_GameSettings.GetNameFromSettings(g_Shell.coopPausePlayer));
        else SetProfileNameOnScreen(0);
        bool any = false; int first = 13;
        for (int i = 12; i > 0; --i) {
            sprintf(name, "bonus%.2d group", i);
            if (g_GameSettings.HasCheat(i - 1)) {
                any = true; SetScript(package, name, "Appear");
                if (package->FindObjectByName(name)) {
                    sprintf(name, "bonus%.2d mark", i);
                    if (GetCheatByIndex(i - 1)) SetScript(package, name, "Show");
                    else SetScript(package, name, "Hide");
                    first = i;
                }
                sprintf(name, "bonus%.2d text", i); EnableButton(package, name);
            } else {
                SetScript(package, name, "Hide");
                sprintf(name, "bonus%.2d mark", i); SetScript(package, name, "Hide");
                sprintf(name, "bonus%.2d text", i); DisableButton(package, name);
            }
        }
        if (first < 13) {
            sprintf(name, "bonus%.2d text", first); FEObject *button = package->FindObjectByName(name);
            if (button) package->SetCurrentButton(engine, button, true);
        }
        if (!any) {
            SetScript(package, "No Bonuses text", "Show");
            FEObject *button = package->FindObjectByName("No Bonuses text");
            if (button) package->SetCurrentButton(engine, button, true);
            EnableButton(package, "No Bonuses text");
        } else {
            SetScript(package, "No Bonuses text", "Hide");
            DisableButton(package, "No Bonuses text");
        }
    } else if (event == 0xc407210) {
        int i;
        for (i = 0; i < 12; ++i)
            if (textHashes[i] == object->hash) break;
        if (i < 12) {
            sprintf(name, "bonus%.2d mark", i + 1);
            if (ToggleCheatByIndex(i)) SetScript(package, name, "Show");
            else SetScript(package, name, "Hide");
        }
    }
    return 0;
}

void DebugMsg(const char *, ...);
bool HandlerBonusOptions::GetCheatByIndex(int index) {
    switch (index) {
    case 0: return g_cheats.allReplayItems;
    case 1: return g_cheats.infiniteAmmo;
    case 2: return g_cheats.oneShotKillsEnemies;
    case 3: return g_cheats.unknown_14;
    case 4: return g_cheats.keepGrenadeSpeed;
    case 5: return g_cheats.unknown_18;
    case 6: return g_cheats.unknown_8;
    case 7: return g_cheats.headShotsOnly;
    case 8: return g_cheats.unknown_2c;
    case 9: return g_cheats.oneHitKills;
    case 10: return g_cheats.invincible;
    case 11: return g_cheats.unknown_c;
    default:
        DebugMsg("Illegal index in GetCheatByIndex: %d\n", index);
        return false;
    }
}
void HandlerBonusOptions::SetCheatByIndex(int index, bool value) {
    switch (index) {
    case 0: g_cheats.allReplayItems = value; break;
    case 1: g_cheats.infiniteAmmo = value; break;
    case 2: g_cheats.oneShotKillsEnemies = value; break;
    case 3: g_cheats.unknown_14 = value; break;
    case 4: g_cheats.keepGrenadeSpeed = value; break;
    case 5: g_cheats.unknown_18 = value; break;
    case 6: g_cheats.unknown_8 = value; break;
    case 7: g_cheats.headShotsOnly = value; break;
    case 8: g_cheats.unknown_2c = value; break;
    case 9: g_cheats.oneHitKills = value; break;
    case 10: g_cheats.invincible = value; break;
    case 11: g_cheats.unknown_c = value; break;
    default:
        DebugMsg("Illegal index in GetCheatByIndex: %d\n", index);
        return;
    }
    g_GameSettings.ActivateCheat(index, value);
}
bool HandlerBonusOptions::ToggleCheatByIndex(int index) {
    bool value = !GetCheatByIndex(index);
    SetCheatByIndex(index, value);
    return value;
}
