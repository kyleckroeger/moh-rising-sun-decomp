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


int HandlerControllerLayout::HandleEvent(unsigned int event, FEObject *object, unsigned long) {
    static unsigned long sCONFIRM_PRESET = FEHashUpper("Confirm Preset");
    static unsigned long sTEMP_CONFIRM_PRESET = FEHashUpper("Temp Confirm Preset");
    static unsigned long sCONTROLLER_SETUP = FEHashUpper("Controller Setup");
    static unsigned long sREVERT_SETTINGS = FEHashUpper("Revert Config");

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
