// HandlerCustomController, the custom controller screen: construction; see docs/Frontend.md.
// AI-assisted GR8E69 reconstruction. See docs/research/frontend-options-handlers.md.
// HandlerCustomController::AreButtonsEqual; see docs/Frontend.md.
#include "FEString.h"
#include "profile.h"
#include <map>
#include "FESimpleImage.h"
#include "FEImage.h"
#include "PackageHandlers.h"
#include "GameSettings.h"
#include <stdio.h>

// The assignable functions, in the screen's order; each starts on the first key of its table.
SFunctionNames controllerFunctionNames[] = {
    {7, 0, "Fire button", "Fire button group", "Fire_TEXT", EShellButtonAnalog},
    {6, 0, "Aim button", "Aim button group", "AimMode_TEXT", EShellButtonAnalog},
    {8, 0, "Reload button", "Reload button group", "Reload_TEXT", EShellButtonDigital},
    {11, 0, "Action button", "Action button group", "Action_TEXT", EShellButtonDigital},
    {9, 0, "Change Weapon button", "Change Weapon button group", "ChangeWeapon_TEXT", EShellButtonDigital},
    {10, 0, "Melee button", "Melee button group", "Melee_TEXT", EShellButtonDigital},
    {4, 0, "Jump button", "Jump button group", "Jump_TEXT", EShellButtonDigital},
    {5, 0, "Crouch button", "Crouch button group", "Crouch_TEXT", EShellButtonDigital},
    {13, 0, "Throw Grenade button", "Throw Grenade button group", "GrenadeThrow_TEXT", EShellButtonDigital},
    {0, 0, "Analog stick button", "Analog stick string", "Move_TEXT", EShellButtonStick}
};
SKeyName analogStickNames[] = {
    {0, "LEFT_STICK_MOVE"}, {1, "RIGHT_STICK_MOVE"}, {2, "ONE_HANDED_LEFT"}, {3, "ONE_HANDED_RIGHT"}
};
SKeyName controllerKeyNames[] = {
    {0x800, "Squ_button"}, {0x200, "Tri_button"}, {0x400, "Cir_button"}, {0x100, "X_button"}, {0x40, "L1_button"},
    {0x20, "R1_button"}, {0x10, "R2_button"}, {1, "DPad_left"}, {2, "DPad_right"}
};
SKeyName analogKeyNames[] = {
    {10, "Squ_button"}, {8, "Tri_button"}, {9, "Cir_button"}, {7, "X_button"}, {0, "L1_button"},
    {1, "R1_button"}, {6, "R2_button"}, {13, "DPad_left"}, {14, "DPad_right"}
};
SAnalogEquivalence analogEquivalence[] = {
    {10, 0x800}, {8, 0x200}, {9, 0x400}, {7, 0x100}, {0, 0x40}, {1, 0x20}, {6, 0x10}, {13, 1}, {14, 2}
};

HandlerCustomController::HandlerCustomController() {}


int HandlerCustomController::HandleEvent(unsigned int event, FEObject *, unsigned long) {
    int direction = 0;
    static unsigned long sREVERT_CONFIG = FEHashUpper("Revert Config");
    if (event == FEHashUpper("Pad_Left")) {
        direction = -1;
    } else if (event == FEHashUpper("Pad_Right")) {
        direction = 1;
    } else if (event == FEHashUpper("Setup Custom") || event == sREVERT_CONFIG) {
        profile = 0;
        if (g_Shell.inMultiplayer || (g_GameFlow.levelIsShell && !g_GameSettings.WasLastGameSinglePlayer())) {
            profile = g_Shell.coopPausePlayer;
            profile = g_GameSettings.GetProfileIndexFromPlayerID(profile);
        } else if (g_Shell.inCoop || (g_GameFlow.levelIsShell && !g_GameSettings.WasLastGameSinglePlayer())) {
            profile = g_Shell.coopPausePlayer;
            profile = g_GameSettings.GetProfileIndexFromPlayerID(profile);
        } else if (g_PauseScreen.paused) {
            profile = g_GameSettings.GetProfileIndexFromPlayerID((signed char)g_PauseScreen.controllingPlayer);
        }
        SetProfileNameOnScreen(g_GameSettings.GetPlayerIDFromProfileIndex(profile));
        if (g_Shell.inMultiplayer || (g_GameFlow.levelIsShell && !g_GameSettings.WasLastGameSinglePlayer()))
            SetObjectString(package, "Profile Name text", g_GameSettings.GetNameFromSettings(g_GameSettings.GetPlayerIDFromProfileIndex(profile)));
        g_GameSettings.GetControllerButtons(profile, g_GameSettings.profile->profiles[profile].controllerSetting - 3, buttons, 14);
        UpdateAllUIButtons();
    } else if (event == FEHashUpper("Confirm Custom")) {
        g_Shell.PlayShellSound((EShellSoundType)11);
        g_GameSettings.SetControllerButtons(profile, g_GameSettings.profile->profiles[profile].controllerSetting - 3, buttons, 14);
        g_GameSettings.InitControllerFromOptions(g_GameSettings.GetPlayerIDFromProfileIndex(profile));
        engine->QueueMessage(FEHashUpper("Game Custom Configuration Validated"), 0, package, (FEObject *)-3, 0);
    } else return 0;

    if (direction) {
        FEObject *button = package->currentButton;
        int index = FindButtonIndex(button->hash);
        if (index < 0) {
            printf("Can't handle button '%s'\n", button->name);
        } else {
            controllerFunctionNames[index].keyIndex = AssignToNextKeyIndex(index, direction);
            UpdateOneButtonUI(package, index, buttons, false);
            UpdateAllUIButtons();
        }
    }
    return 0;
}


void HandlerCustomController::UpdateOneButtonUI(FEPackage *screen, int index, short *keys, bool conflict) {
    static unsigned long sLEFT_STICK_X_AXIS = FEHashUpper("Left Stick X Axis group");
    static unsigned long sLEFT_STICK_Y_AXIS = FEHashUpper("Left Stick Y Axis group");
    static unsigned long sRIGHT_STICK_X_AXIS = FEHashUpper("Right Stick X Axis group");
    static unsigned long sRIGHT_STICK_Y_AXIS = FEHashUpper("Right Stick Y Axis group");
    static unsigned long sMOVE_X_AXIS = FEHashUpper("Move_leftright");
    static unsigned long sMOVE_Y_AXIS = FEHashUpper("Move_updown");
    static unsigned long sROTATE_X_AXIS = FEHashUpper("Rotate_leftright");
    static unsigned long sROTATE_Y_AXIS = FEHashUpper("Rotate_updown");

    const char *group = controllerFunctionNames[index].keyGroup;
    const char *indicator = controllerFunctionNames[index].indicator;
    FEObject *button = screen->FindObjectByName(group);
    if (!button) {
        printf("Can't find object named '%s'\n", group);
        return;
    }
    switch (controllerFunctionNames[index].type) {
    case EShellButtonDigital:
        SetGroupShowOnly((FEGroup *)button, controllerKeyNames[controllerFunctionNames[index].keyIndex].name);
        keys[controllerFunctionNames[index].button] = controllerKeyNames[controllerFunctionNames[index].keyIndex].key;
        break;
    case EShellButtonAnalog: {
        const char *name = analogKeyNames[controllerFunctionNames[index].keyIndex].name;
        SetGroupShowOnly((FEGroup *)button, name);
        keys[controllerFunctionNames[index].button] = analogKeyNames[controllerFunctionNames[index].keyIndex].key;
        printf("Button '%s' has key '%s'\n", group, name);
        break;
    }
    case EShellButtonStick: {
        const char *name = analogStickNames[controllerFunctionNames[index].keyIndex].name;
        if (button->type == 2) {
            FEWideString *label = g_Shell.localizer->GetString(name, 0);
            if (label) {
                ((FEString *)button)->text = label->text;
                button->flags |= 0x400000;
            }
        }
        switch (analogStickNames[controllerFunctionNames[index].keyIndex].key) {
        case 0: {
            unsigned long groupAxis = sLEFT_STICK_X_AXIS;
            unsigned long functionAxis = sMOVE_X_AXIS;
            keys[0] = 18;
            keys[3] = 17;
            keys[1] = 16;
            keys[2] = 15;
            SetGroupShowOnly(groupAxis, functionAxis);
            SetGroupShowOnly(sLEFT_STICK_Y_AXIS, sMOVE_Y_AXIS);
            SetGroupShowOnly(sRIGHT_STICK_X_AXIS, sROTATE_X_AXIS);
            SetGroupShowOnly(sRIGHT_STICK_Y_AXIS, sROTATE_Y_AXIS);
            break;
        }
        case 1: {
            unsigned long groupAxis = sRIGHT_STICK_X_AXIS;
            unsigned long functionAxis = sMOVE_X_AXIS;
            keys[0] = 16;
            keys[3] = 15;
            keys[1] = 18;
            keys[2] = 17;
            SetGroupShowOnly(groupAxis, functionAxis);
            SetGroupShowOnly(sRIGHT_STICK_Y_AXIS, sMOVE_Y_AXIS);
            SetGroupShowOnly(sLEFT_STICK_X_AXIS, sROTATE_X_AXIS);
            SetGroupShowOnly(sLEFT_STICK_Y_AXIS, sROTATE_Y_AXIS);
            break;
        }
        case 2: {
            unsigned long groupAxis = sLEFT_STICK_X_AXIS;
            unsigned long functionAxis = sROTATE_X_AXIS;
            keys[0] = 18;
            keys[3] = 15;
            keys[1] = 16;
            keys[2] = 17;
            SetGroupShowOnly(groupAxis, functionAxis);
            SetGroupShowOnly(sLEFT_STICK_Y_AXIS, sMOVE_Y_AXIS);
            SetGroupShowOnly(sRIGHT_STICK_X_AXIS, sMOVE_X_AXIS);
            SetGroupShowOnly(sRIGHT_STICK_Y_AXIS, sROTATE_Y_AXIS);
            break;
        }
        case 3: {
            unsigned long groupAxis = sRIGHT_STICK_X_AXIS;
            unsigned long functionAxis = sROTATE_X_AXIS;
            keys[0] = 16;
            keys[3] = 17;
            keys[1] = 18;
            keys[2] = 15;
            SetGroupShowOnly(groupAxis, functionAxis);
            SetGroupShowOnly(sRIGHT_STICK_Y_AXIS, sMOVE_Y_AXIS);
            SetGroupShowOnly(sLEFT_STICK_X_AXIS, sMOVE_X_AXIS);
            SetGroupShowOnly(sLEFT_STICK_Y_AXIS, sROTATE_Y_AXIS);
            break;
        }
        }
        printf("Button '%s' has key '%s'\n", group, name);
        break;
    }
    }
    // Both paths select the same script in GR8E69.
    if (conflict)
        SetScript(package, indicator, "Show");
    else
        SetScript(package, indicator, "Show");
}

// HandlerCustomController's key table lookups. See docs/Frontend.md.
int HandlerCustomController::FindKeyIndex(short key, EShellButtonType type) {
    switch (type) {
    case EShellButtonDigital:
        for (int i = 0; i < 9; i++) {
            if (controllerKeyNames[i].key == key) {
                return i;
            }
        }
        break;
    case EShellButtonAnalog:
        for (int i = 0; i < 9; i++) {
            if (analogKeyNames[i].key == key) {
                return i;
            }
        }
        break;
    case EShellButtonStick:
        for (int i = 0; i < 4; i++) {
            if (analogStickNames[i].key == key) {
                return i;
            }
        }
        break;
    }
    return 0;
}
int HandlerCustomController::FindButtonIndex(unsigned int hash) {
    int count = 10;
    for (int i = 0; i < count; i++) {
        if (hash == FEHashUpper(controllerFunctionNames[i].name)) {
            return i;
        }
    }
    return -1;
}
int HandlerCustomController::GetNumKeyNames(EShellButtonType type) {
    int count = 0;
    switch (type) {
    case EShellButtonDigital:
        count = 9;
        break;
    case EShellButtonAnalog:
        count = 9;
        break;
    case EShellButtonStick:
        count = 4;
        break;
    }
    return count;
}
int HandlerCustomController::GetNumAssignableFunctions() { return 10; }
int HandlerCustomController::AssignToNextKeyIndex(int function, int step) {
    if (step > 0) {
        g_Shell.PlayShellSound((EShellSoundType)6);
    } else {
        g_Shell.PlayShellSound((EShellSoundType)7);
    }
    int index = controllerFunctionNames[function].keyIndex + step;
    int count = GetNumKeyNames(controllerFunctionNames[function].type);
    if (index < 0) {
        index = count - 1;
    } else if (index >= count) {
        index = 0;
    }
    return index;
}

int HandlerCustomController::UpdateAllUIButtons() {
    int anyConflict = 0;
    int count = GetNumAssignableFunctions();
    for (int i = 0; i < count; ++i) {
        unsigned short key = 0xffff;
        bool conflict = false;
        if (controllerFunctionNames[i].type != EShellButtonStick) {
            controllerFunctionNames[i].keyIndex = FindKeyIndex(buttons[controllerFunctionNames[i].button], controllerFunctionNames[i].type);
            for (int j = 0; j < count; ++j) {
                if (i != j && AreButtonsEqual(&controllerFunctionNames[i], &controllerFunctionNames[j])) {
                    conflict = true;
                    anyConflict = 1;
                    break;
                }
            }
        } else {
            if (buttons[0] == 18 && buttons[3] == 17 && buttons[1] == 16 && buttons[2] == 15)
                key = 0;
            else if (buttons[0] == 16 && buttons[3] == 15 && buttons[1] == 18 && buttons[2] == 17)
                key = 1;
            else if (buttons[0] == 18 && buttons[3] == 15 && buttons[1] == 16 && buttons[2] == 17)
                key = 2;
            else if (buttons[0] == 16 && buttons[3] == 17 && buttons[1] == 18 && buttons[2] == 15)
                key = 3;
            controllerFunctionNames[i].keyIndex = FindKeyIndex(key, controllerFunctionNames[i].type);
        }
        UpdateOneButtonUI(package, i, buttons, conflict);
    }

    if (g_GameFlow.levelIsShell) {
        FEWideString *label;
        if (g_GameSettings.profile->profiles[profile].controllerSetting == 3)
            label = g_Shell.localizer->GetString("CUSTOM_1", 0);
        else
            label = g_Shell.localizer->GetString("CUSTOM_2", 0);
        if (label) SetObjectString(package, "Config name text", label);
    }
    // The original uses the same display logic for both conflict results.
    if (anyConflict) {
        if (g_GameFlow.levelIsShell) {
            SetScript(package, "Config Invalid text", "Hide");
        } else {
            SetScript(package, "Configuration name", "Show");
            FEWideString *label;
            if (g_GameSettings.profile->profiles[profile].controllerSetting == 3)
                label = g_Shell.localizer->GetString("CUSTOM_1", 0);
            else
                label = g_Shell.localizer->GetString("CUSTOM_2", 0);
            if (label) SetObjectString(package, "Configuration name", label);
        }
    } else {
        if (g_GameFlow.levelIsShell) {
            SetScript(package, "Config Invalid text", "Hide");
        } else {
            SetScript(package, "Configuration name", "Show");
            FEWideString *label;
            if (g_GameSettings.profile->profiles[profile].controllerSetting == 3)
                label = g_Shell.localizer->GetString("CUSTOM_1", 0);
            else
                label = g_Shell.localizer->GetString("CUSTOM_2", 0);
            if (label) SetObjectString(package, "Configuration name", label);
        }
    }
    return anyConflict;
}

int HandlerCustomController::AreButtonsEqual(SFunctionNames *a, SFunctionNames *b) {
    if (a->type == b->type) {
        return buttons[a->button] == buttons[b->button];
    }
    if (a->type == EShellButtonStick || b->type == EShellButtonStick) {
        return 0;
    }
    int analog;
    int digital;
    if (a->type == EShellButtonAnalog) {
        analog = buttons[a->button];
        digital = buttons[b->button];
    } else {
        analog = buttons[b->button];
        digital = buttons[a->button];
    }
    if (analog == -1 || digital == -1) {
        return 0;
    }
    for (int i = 0; i < 9; i++) {
        if (analogEquivalence[i].analog == analog) {
            return analogEquivalence[i].digital == digital;
        }
    }
    return 0;
}
