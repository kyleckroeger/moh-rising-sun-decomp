// AI-assisted GR8E69 reconstruction. See docs/research/frontend-options-handlers.md.
#include "FEString.h"
#include "profile.h"
#include <map>
#include "FESimpleImage.h"
#include "FEImage.h"
#include "PackageHandlers.h"
#include "GameSettings.h"
#include <stdio.h>

HandlerControllerLayout::HandlerControllerLayout() {
    char name[24];
    int index;
    for (index = 0; index < 3; ++index) {
        sprintf(name, "Preset %d", index + 1);
        buttonHashes[index] = FEHashUpper(name);
    }
    for (int j = 0; j < 2; ++j) {
        sprintf(name, "Custom %d", j + 1);
        buttonHashes[index++] = FEHashUpper(name);
    }
    profile = 0;
}

extern unsigned long sCONFIRM_PRESET asm("sCONFIRM_PRESET.3441");
extern int sCONFIRM_PRESETGuard asm("_.tmp_0.3442");
extern unsigned long sTEMP_CONFIRM_PRESET asm("sTEMP_CONFIRM_PRESET.3443");
extern int sTEMP_CONFIRM_PRESETGuard asm("_.tmp_1.3444");
extern unsigned long sCONTROLLER_SETUP asm("sCONTROLLER_SETUP.3445");
extern int sCONTROLLER_SETUPGuard asm("_.tmp_2.3446");
extern unsigned long sREVERT_SETTINGS asm("sREVERT_SETTINGS.3447");
extern int sREVERT_SETTINGSGuard asm("_.tmp_3.3448");

int HandlerControllerLayout::HandleEvent(unsigned int event, FEObject *object, unsigned long) {
    if (!sCONFIRM_PRESETGuard) {
        sCONFIRM_PRESET = FEHashUpper("Confirm Preset");
        sCONFIRM_PRESETGuard = 1;
    }
    if (!sTEMP_CONFIRM_PRESETGuard) {
        sTEMP_CONFIRM_PRESET = FEHashUpper("Temp Confirm Preset");
        sTEMP_CONFIRM_PRESETGuard = 1;
    }
    if (!sCONTROLLER_SETUPGuard) {
        sCONTROLLER_SETUP = FEHashUpper("Controller Setup");
        sCONTROLLER_SETUPGuard = 1;
    }
    if (!sREVERT_SETTINGSGuard) {
        sREVERT_SETTINGS = FEHashUpper("Revert Config");
        sREVERT_SETTINGSGuard = 1;
    }

    if (event == sCONTROLLER_SETUP) {
        profile = 0;
        if (g_Shell.inMultiplayer || g_Shell.inCoop || (g_GameFlow.levelIsShell && !g_GameSettings.WasLastGameSinglePlayer())) {
            profile = g_Shell.coopPausePlayer;
            profile = g_GameSettings.GetProfileIndexFromPlayerID(profile);
        }
        if (g_PauseScreen.paused) {
            profile = (signed char)g_PauseScreen.controllingPlayer;
            profile = g_GameSettings.GetProfileIndexFromPlayerID(profile);
        }
        SetProfileNameOnScreen(g_GameSettings.GetPlayerIDFromProfileIndex(profile));
        currentLayout = g_GameSettings.profile->profiles[profile].controllerSetting;
        savedLayout = currentLayout;
        FEObject *button = package->FindObjectByHash(buttonHashes[currentLayout]);
        DisableButton(package, "Preset 4");
        package->SetCurrentButton(engine, button, true);
        if (g_Shell.inMultiplayer) {
            SetScript(package, "Preset 1", "MPHide");
            SetScript(package, "Preset 2", "MPHide");
            SetScript(package, "Preset 3", "MPHide");
            SetScript(package, "Preset 4", "MPHide");
            SetScript(package, "Custom 1", "MPHide");
            SetScript(package, "Custom 2", "MPHide");
        }
    } else if (event == sCONFIRM_PRESET) {
        int index = profile;
        int i;
        for (i = 0; i < 5; ++i)
            if (object->hash == buttonHashes[i]) break;
        g_GameSettings.profile->profiles[index].controllerSetting = i;
        savedLayout = currentLayout = i;
    } else if (event == sTEMP_CONFIRM_PRESET) {
        int index = profile;
        int i;
        for (i = 0; i < 5; ++i)
            if (object->hash == buttonHashes[i]) break;
        g_GameSettings.profile->profiles[index].controllerSetting = i;
    } else if (event == sREVERT_SETTINGS) {
        int index = profile;
        currentLayout = savedLayout;
        g_GameSettings.profile->profiles[index].controllerSetting = savedLayout;
        FEObject *button = package->FindObjectByHash(buttonHashes[currentLayout]);
        package->SetCurrentButton(engine, button, true);
    } else {
        printf("Unknown event %x from package '%s'\n", event, package->name);
        return 0;
    }
    g_GameSettings.InitControllerFromOptions(g_GameSettings.GetPlayerIDFromProfileIndex(profile));
    return 0;
}
