// AI-assisted GR8E69 reconstruction; see docs/research/frontend-screens.md.
#include "PackageHandlers.h"
#include "Shell.h"
#include "GameSettingsViews.h"
#include <stdio.h>
enum GcSwapDiscsMode { GcSwapDiscsMode0 = 0 };
int LevelExistsOnCurrentDisc(int, int);
int SwapDiscs(GcSwapDiscsMode);

static inline int SplitMode() {
    const SMPSetup *setup = MPSetup();
    if (!setup->splitQuad)
        return setup->splitVertical;
    return 2;
}

static inline void StoreSplit(const int &split) {
    MPSetup()->splitQuad = split == 2;
    MPSetup()->splitVertical = split == 1;
}

int HandlerCoopGameOptions::HandleEvent(unsigned int event, FEObject *, unsigned long) {
    int direction = 0; unsigned int sound = 17;
    static unsigned int sEnableInputs = FEHashUpper("Enable_All_Inputs");
    static int splitSequence[2] = {1, 0};
    if (event == FEHashUpper("Start Coop Multiplayer")) {
        int failed = 0;
        if (!LevelExistsOnCurrentDisc(5, g_GameSettings.nextLevel)) failed = SwapDiscs((GcSwapDiscsMode)1);
        if (!failed) {
            if (mSaveSlot != -1) g_GameSettings.RestoreSaveData(mSaveSlot, g_Shell.inCoop ? g_Shell.coopPausePlayer : 0);
            g_Shell.SetStartMPDataFromShell();
        } else engine->QueueMessage(sEnableInputs, 0, 0, (FEObject *)-2, 0);
    }
    if (event == FEHashUpper("Pad_Left")) direction = -1;
    else if (event == FEHashUpper("Pad_Right")) direction = 1;
    else if (event == FEHashUpper("Pad_Back")) {
        mSaveSlot = -1; engine->QueueMessage(FEHashUpper("Go Back"), 0, 0, (FEObject *)-2, 0);
    }
    if (direction) {
        FEObject *button = package->currentButton;
        if (button->hash != FEHashUpper("MapSelectionButton")) {
            if (button->hash == FEHashUpper("FFSelectionButton")) {
                MPSetup()->friendlyFire = !MPSetup()->friendlyFire;
                sound = MPSetup()->friendlyFire;
            } else if (button->hash == FEHashUpper("SplitButton")) {
                int split = SplitMode();
                split = GetNextEntryInSequence(splitSequence, 2, direction, split);
                StoreSplit(split);
                sound = MPSetup()->splitVertical;
            } else if (button->hash == FEHashUpper("ShareHealthButton")) {
                MPSetup()->shareHealth = !MPSetup()->shareHealth;
                sound = MPSetup()->shareHealth;
            } else if (button->hash == FEHashUpper("ShareAmmoButton")) {
                MPSetup()->shareAmmo = !MPSetup()->shareAmmo;
                sound = MPSetup()->shareAmmo;
            } else printf("Unknown controller option '%s'!\n", button->name);
        }
    }
    if (sound != 17) g_Shell.PlayShellSound((EShellSoundType)sound);
    SetOptionsProperties(); return 0;
}
