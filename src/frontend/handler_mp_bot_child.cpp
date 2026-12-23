// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-bots.md.
#include "PackageHandlers.h"
#include "GameSettings.h"
#include "FEngine.h"
#include "FEColor.h"
#include "PlacementNew.h"
#include <stdio.h>

#include "handlers/MPBotBox.h"

extern char temp[64];
extern int MoveMe(int, int, int, int);

// The parent and child share labels in the original file's string pool.
// Fixed capacities include the original four-byte alignment.
struct ShortLabel { char text[8]; };
struct MessageName { char text[20]; };
struct ScriptName { char text[12]; };
static const ShortLabel Hide __attribute__((section(".rodata.Hide"))) = {"Hide"};
static const MessageName MPBotParentClose __attribute__((section(".rodata.MPBotParentClose"))) = {"MPBot Parent Close"};
static const ScriptName Highlight __attribute__((section(".rodata.Highlight"))) = {"Highlight"};
static const struct {
    char ColorFormat[8];
    char ButtonGroup[12];
    char PlayerButtonFormat[16];
    char NoFlash[8];
} common __attribute__((section(".rodata.common"))) = {
    "Color%d", "ButtonGroup", "PlayerButton%d", "NoFlash"
};
static const struct {
    char ReadyButton[12];
    char ToggleEditMode[16];
    char Flash[8];
    char TeamButtonFormat[16];
    char NoFlashHide[12];
    char Pad_Down[12];
    char Pad_Up[8];
    char Pad_Left[12];
    char Pad_Right[12];
} controls = {
    "ReadyButton", "ToggleEditMode", "Flash", "TeamButton%d", "NoFlashHide",
    "Pad_Down", "Pad_Up", "Pad_Left", "Pad_Right"
};

extern FEColor mywhite asm("mywhite.3312");
extern int whiteGuard asm("_.tmp_0.3313");
extern unsigned long readyHash asm("uREADY.3314");
extern int readyGuard asm("_.tmp_1.3315");

int HandlerMPBotChild::Init(const char *) {
    int mask = g_Shell.mpPlayerCount;
    int number = -1;
    int i = 0;
    int count = 0;
    for (count = i = 0; i < 4; ++i) {
        int bit = 1 << i;
        if (mask & bit) {
            ++count;
            if (package->controlMask & bit) number = count;
        }
    }
    player = number;
    sprintf(temp, common.ColorFormat, number);
    SetScript(package, common.ButtonGroup, temp);
    sprintf(temp, common.PlayerButtonFormat, number);
    --number;
    FEObject *button = package->FindObjectByName(temp);
    package->SetCurrentButton(engine, button, false);
    SetScript(package, temp, common.NoFlash);
    editing = 0;
    column = number % 4;
    row = number / 4;
    int owner = package->controlMask;
    PlayerBoxes[column][row].owner = owner;
    for (int i = 0; i < 4; ++i) {
        PlayerBoxes[i][2].owner = 0;
        PlayerBoxes[i][2].bot = 0;
        PlayerBoxes[i][2].skin = 0;
        PlayerBoxes[i][2].team = 0;
    }
    return 0;
}

int HandlerMPBotChild::HandleEvent(unsigned int event, FEObject *, unsigned long) {
    if (!whiteGuard) {
        new (&mywhite) FEColor(0xffffffff);
        whiteGuard = 1;
    }
    if (!readyGuard) {
        readyHash = FEHashUpper(controls.ReadyButton);
        readyGuard = 1;
    }
    int direction;
    FEObject *button = package->currentButton;
    if (event == FEHashUpper(controls.ToggleEditMode) && button) {
        if (readyHash == button->hash) {
            engine->QueueMessage(FEHashUpper(MPBotParentClose.text), 0, package, (FEObject *)-2, 0);
            g_Shell.PlayShellSound((EShellSoundType)11);
        } else {
            editing ^= 1;
            int sound = 0;
            if (editing) sound = 1;
            g_Shell.PlayShellSound((EShellSoundType)sound);
            if (editing) {
                SetScript(package, button->hash, controls.Flash);
            } else {
                sprintf(temp, common.PlayerButtonFormat, column + row * 4 + 1);
                button = package->FindObjectByName(temp);
                if (button->currentScript->hash != FEHashUpper(controls.Flash)) {
                    package->SetCurrentButton(engine, button, false);
                    SetScript(package, button->hash, common.NoFlash);
                    sprintf(temp, controls.TeamButtonFormat, column + row * 4 + 1);
                    button = package->FindObjectByName(temp);
                    SetScript(package, temp, controls.NoFlashHide);
                } else {
                    SetScript(package, button->hash, common.NoFlash);
                }
                sprintf(temp, common.ColorFormat, player);
                SetScript(package, common.ButtonGroup, temp);
            }
        }
    } else if (editing) {
        if (event == FEHashUpper(controls.Pad_Down)) direction = 2;
        else if (event == FEHashUpper(controls.Pad_Up)) direction = 1;
        else direction = 0;
        if (direction) {
            sprintf(temp, common.PlayerButtonFormat, column + row * 4 + 1);
            button = package->FindObjectByName(temp);
            if (button) {
                if (button->currentScript->hash == FEHashUpper(controls.Flash)) {
                    SetScript(package, temp, controls.NoFlashHide);
                    sprintf(temp, controls.TeamButtonFormat, column + row * 4 + 1);
                    button = package->FindObjectByName(temp);
                    package->SetCurrentButton(engine, button, false);
                    SetScript(package, temp, controls.Flash);
                } else {
                    SetScript(package, temp, controls.Flash);
                    package->SetCurrentButton(engine, button, false);
                    sprintf(temp, controls.TeamButtonFormat, column + row * 4 + 1);
                    button = package->FindObjectByName(temp);
                    SetScript(package, temp, controls.NoFlashHide);
                }
                g_Shell.PlayShellSound((EShellSoundType)10);
            }
        }
    } else {
        if (event == FEHashUpper(controls.Pad_Up)) direction = 1;
        else if (event == FEHashUpper(controls.Pad_Down)) direction = 2;
        else if (event == FEHashUpper(controls.Pad_Left)) direction = 3;
        else if (event == FEHashUpper(controls.Pad_Right)) direction = 4;
        else direction = 0;
        if (direction) {
            int next = MoveMe(package->controlMask, column, row, direction);
            if (next != -1) {
                if (row == 2) {
                    SetScript(package, controls.ReadyButton, Hide.text);
                } else {
                    sprintf(temp, common.PlayerButtonFormat, column + row * 4 + 1);
                    SetScript(package, temp, controls.NoFlashHide);
                }
                column = next % 4;
                row = next / 4;
                if (row == 2) {
                    SetScript(package, controls.ReadyButton, Highlight.text);
                    button = package->FindObjectByName(controls.ReadyButton);
                    package->SetCurrentButton(engine, button, false);
                } else {
                    sprintf(temp, common.PlayerButtonFormat, column + row * 4 + 1);
                    SetScript(package, temp, common.NoFlash);
                    button = package->FindObjectByName(temp);
                    package->SetCurrentButton(engine, button, false);
                }
            }
            g_Shell.PlayShellSound((EShellSoundType)10);
        }
    }
    return 0;
}
