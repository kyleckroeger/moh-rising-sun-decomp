// AI-assisted GR8E69 reconstruction. See docs/research/frontend-options-handlers.md.
#include "FEString.h"
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "Sphere.h"
#include "GameObjects.h"
#include "FESimpleImage.h"
#include "FEImage.h"
#include "PackageHandlers.h"
#include "GameSettingsViews.h"
#include "PlayerObject.h"

int HandlerHUDPreferences::HandleEvent(unsigned int event, FEObject *, unsigned long) {
    int direction = 0;
    int player = 0;
    if (g_GameFlow.levelIsShell) {
        if (g_Shell.inMultiplayer || !g_GameSettings.WasLastGameSinglePlayer()) {
            player = g_Shell.coopPausePlayer;
            SetScript(package, "Controller Options Choreo", "MPMode");
        } else if (g_Shell.inCoop || (g_GameFlow.levelIsShell && !g_GameSettings.WasLastGameSinglePlayer())) {
            player = g_Shell.coopPausePlayer;
            SetScript(package, "Controller Options Choreo", "SPMode");
        }
    } else if (g_PauseScreen.paused) {
        player = (signed char)g_PauseScreen.controllingPlayer;
    }

    if (event == FEHashUpper("Pad_Left")) {
        direction = -1;
        g_Shell.PlayShellSound((EShellSoundType)0);
    } else if (event == FEHashUpper("Pad_Right")) {
        direction = 1;
        g_Shell.PlayShellSound((EShellSoundType)1);
    } else if (event == FEHashUpper("HUD Setup")) {
        SetProfileNameOnScreen(player);
        SControllerPrefs prefs = g_GameSettings.profile->profiles[g_GameSettings.GetProfileIndexFromPlayerID(player)].controllerPrefs;
        hudOn = g_GameSettings.profile->profiles[player].hudOption;
        crosshairs = prefs.crosshairs != 0;
    } else if (event == FEHashUpper("HUD Config Confirm")) {
        SControllerPrefs prefs = g_GameSettings.profile->profiles[g_GameSettings.GetProfileIndexFromPlayerID(player)].controllerPrefs;
        prefs.crosshairs = crosshairs;
        g_GameSettings.profile->profiles[g_GameSettings.GetProfileIndexFromPlayerID(player)].controllerPrefs = prefs;
        g_GameSettings.profile->profiles[player].hudOption = hudOn;
        if (!g_GameFlow.levelIsShell) {
            CPlayerObject *view = g_scene.GetPlayer(player);
            view->hud.hudOption = g_GameSettings.profile->profiles[player].hudOption;
        }
    } else if (event == FEHashUpper("HUD Config Revert")) {
        hudOn = g_GameSettings.profile->profiles[player].hudOption;
        SControllerPrefs prefs = g_GameSettings.profile->profiles[g_GameSettings.GetProfileIndexFromPlayerID(player)].controllerPrefs;
        crosshairs = prefs.crosshairs != 0;
    } else {
        printf("Unknown event %x from audio config screen\n", event);
        return 0;
    }
    if (direction) {
        FEObject *button = package->currentButton;
        if (button->hash == FEHashUpper("HUD button")) {
            hudOn ^= 1;
            if (hudOn) g_Shell.PlayShellSound((EShellSoundType)1);
            else g_Shell.PlayShellSound((EShellSoundType)0);
        } else if (button->hash == FEHashUpper("Crosshairs button")) {
            crosshairs ^= 1;
            if (crosshairs) g_Shell.PlayShellSound((EShellSoundType)1);
            else g_Shell.PlayShellSound((EShellSoundType)0);
        } else {
            printf("Unknown HUD option '%s'!\n", button->name);
        }
    }
    if (hudOn) {
        SetScript(package, "HUD Automatic", "Hide");
        SetScript(package, "HUD On", "Show");
    } else {
        SetScript(package, "HUD Automatic", "Show");
        SetScript(package, "HUD On", "Hide");
    }
    if (crosshairs) {
        SetScript(package, "Crosshairs On", "Show");
        SetScript(package, "Crosshairs Off", "Hide");
    } else {
        SetScript(package, "Crosshairs On", "Hide");
        SetScript(package, "Crosshairs Off", "Show");
    }
    return 0;
}
