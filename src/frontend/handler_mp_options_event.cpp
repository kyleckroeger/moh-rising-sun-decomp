// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#include "PackageHandlers.h"
#include "GameSettingsViews.h"
#include "handlers/MPOptionLabels.h"

enum GcSwapDiscsMode { GcSwapDiscsMode0 = 0 };
int LevelExistsOnCurrentDisc(int, int);
int SwapDiscs(GcSwapDiscsMode);

static const char padBack[12] __attribute__((section(".rodata.padBack"))) = "Pad_Back";
static const char padLeft[12] __attribute__((section(".rodata.padLeft"))) = "Pad_Left";
static const char padRight[12] __attribute__((section(".rodata.padRight"))) = "Pad_Right";

static const char enableInputs[20] __attribute__((section(".rodata.enableInputs"))) = "Enable_All_Inputs";
static const char startMultiplayer[20] __attribute__((section(".rodata.startMultiplayer"))) = "Start Multiplayer";
static const char controllerLayout[24] __attribute__((section(".rodata.controllerLayout"))) = "Goto Controller Layout";
static const char controllerOptions[24] __attribute__((section(".rodata.controllerOptions"))) = "Goto Controller Options";
static const char mainMenu[20] __attribute__((section(".rodata.mainMenu"))) = "Launch Main Menu";
static const char splitScreen[20] __attribute__((section(".rodata.splitScreen"))) = "Launch 4Way Split";

int HandlerMPGameOptions::HandleEvent(unsigned int event, FEObject *, unsigned long value) {
    int direction = 0;
    static unsigned int sEnableInputs = FEHashUpper(enableInputs);
    if (event == FEHashUpper(startMultiplayer)) {
        int failed = 0;
        if (!LevelExistsOnCurrentDisc(2, mapIndex)) failed = SwapDiscs((GcSwapDiscsMode)1);
        if (!failed) {
            g_GameSettings.SetNextMissionAndLevel(2, mapIndex, 0);
            MPSetup()->flags |= 0x40000000;
            g_GameSettings.profile->unknown_3201c[2] = 2;
            g_GameSettings.profile->unknown_3201c[3] = mapIndex;
            g_GameFlow.startingMP = 1;
            g_GameSettings.profile->unknown_321e6 = g_GameSettings.profile->teams;
            g_GameSettings.profile->unknown_321e5 = g_Shell.mpPlayerCount;
        } else engine->QueueMessage(sEnableInputs, 0, 0, (FEObject *)-2, 0);
    } else if (event == FEHashUpper(controllerLayout) || event == FEHashUpper(controllerOptions)) {
        int slot = 0;
        unsigned char players = g_Shell.mpPlayerCount;
        int i = 0;
        for (i = 0; i < 4; ++i) {
            unsigned int bit = 1 << i;
            if (players & bit) {
                if (value & bit) {
                    g_Shell.coopPausePlayer = slot;
                    break;
                }
                ++slot;
            }
        }
    } else if (event == FEHashUpper(padBack)) {
        if (g_GameFlow.levelIsShell && !g_GameSettings.WasLastGameSinglePlayer())
            engine->QueueMessage(FEHashUpper(mainMenu), 0, package, (FEObject *)-3, 0);
        else
            engine->QueueMessage(FEHashUpper(splitScreen), 0, package, (FEObject *)-3, 0);
    }
    if (event == FEHashUpper(padLeft)) direction = -1;
    else if (event == FEHashUpper(padRight)) direction = 1;

    if (direction) {
        FEObject *button = package->currentButton;
        if (button->hash == FEHashUpper("MapSelectionButton")) {
            g_Shell.PlayShellSound((EShellSoundType)1);
            if (direction > 0) {
                SetNextObjectListIndex((char *)lists.map);
                SetNextObjectListIndex((char *)lists.levelPics);
            } else {
                SetPrevObjectListIndex((char *)lists.map);
                SetPrevObjectListIndex((char *)lists.levelPics);
            }
            mapIndex = GetObjectListIndex((char *)lists.map);
        } else if (button->hash == FEHashUpper("WeaponSelectionButton")) {
            g_Shell.PlayShellSound((EShellSoundType)1);
            if (direction > 0) {
                SetNextObjectListIndex((char *)lists.weapons);
                SetNextObjectListIndex((char *)lists.family);
                if (GetObjectListIndex((char *)lists.weapons) == 9) {
                    SetNextObjectListIndex((char *)lists.weapons);
                    SetNextObjectListIndex((char *)lists.family);
                }
            } else {
                SetPrevObjectListIndex((char *)lists.weapons);
                SetPrevObjectListIndex((char *)lists.family);
                if (GetObjectListIndex((char *)lists.weapons) == 9) {
                    SetPrevObjectListIndex((char *)lists.weapons);
                    SetPrevObjectListIndex((char *)lists.family);
                }
            }
            MPSetup()->weaponSet = GetObjectListIndex((char *)lists.weapons);
        } else if (button->hash == FEHashUpper("TimeSelectionButton")) {
            g_Shell.PlayShellSound((EShellSoundType)1);
            if (MPSetup()->timeLimit == 5 && direction < 0) MPSetup()->timeLimit = 60;
            else {
                MPSetup()->timeLimit += direction * 5;
                if (MPSetup()->timeLimit > 60) MPSetup()->timeLimit = 5;
            }
        } else if (button->hash == FEHashUpper("KillSelectionButton")) {
            g_Shell.PlayShellSound((EShellSoundType)1);
            if (MPSetup()->scoreLimit == 0 && direction < 0) MPSetup()->scoreLimit = 255;
            else if (MPSetup()->scoreLimit == 255 && direction > 0) MPSetup()->scoreLimit = 0;
            else if (MPSetup()->scoreLimit < 10 || (MPSetup()->scoreLimit == 10 && direction < 0))
                MPSetup()->scoreLimit += direction;
            else MPSetup()->scoreLimit += direction * 5;
        } else if (button->hash == FEHashUpper("FFSelectionButton")) {
            g_Shell.PlayShellSound((EShellSoundType)1);
            MPSetup()->friendlyFire = !MPSetup()->friendlyFire;
        } else if (button->hash == FEHashUpper("GameTypeButton")) {
            g_Shell.PlayShellSound((EShellSoundType)1);
            MPSetup()->teams = !MPSetup()->teams;
            if (g_GameSettings.profile->teams && !mBalanceOnce) {
                mBalanceOnce = 1;
                BalanceTeam();
            }
        } else printf("Unknown controller option '%s'!\n", button->name);
    }
    SetOptionsProperties();
    return 0;
}
