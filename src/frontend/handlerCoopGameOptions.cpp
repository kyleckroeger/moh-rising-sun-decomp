// HandlerCoopGameOptions, the co-op options screen: setup; see docs/Frontend.md.
// AI-assisted GR8E69 reconstruction; see docs/research/frontend-screens.md.
// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#include "FEString.h"
#include "profile.h"
#include <map>
#include "FESimpleImage.h"
#include "PackageHandlers.h"
#include "GameSettingsViews.h"
#include "Shell.h"
#include <stdio.h>

unsigned int HandlerCoopGameOptions::mSaveSlot = -1;

int HandlerCoopGameOptions::Init(const char *) {
    SetScript(package, "MapNumberText", "Show");
    mapNumberText = package->FindObjectByName("MapNumberText");
    MPSetup()->flags &= ~0x00800000;
    MPSetup()->flags &= ~0x20000000;
    MPSetup()->flags &= ~0x10000000;
    MPSetup()->flags |= 0x04000000;
    MPSetup()->flags |= 0x02000000;
    SetOptionsProperties();
    return 0;
}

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

void HandlerCoopGameOptions::SetOptionsProperties() {
    const char *friendlyFire[] = {"FFOn", "FFOff"};
    ShowOption(friendlyFire, 2, !g_GameSettings.profile->friendlyFire);
    MPSetup()->flags &= ~0x20000000;
    const char *split[] = {"SplitAuto", "SplitVertical", "SplitHorizontal"};
    ShowOption(split, 3, MPSetup()->flags & 0x20000000 ? 0 : MPSetup()->flags & 0x10000000 ? 1 : 2);
    const char *health[] = {"ShareHealthOn", "ShareHealthOff"};
    ShowOption(health, 2, !(MPSetup()->flags & 0x04000000));
    const char *ammo[] = {"ShareAmmoOn", "ShareAmmoOff"};
    ShowOption(ammo, 2, !(MPSetup()->flags & 0x02000000));
}

int HandlerCoopGameOptions::ShowOption(const char **names, unsigned int count, unsigned int selected) {
    if (selected >= count) return 0;
    while (count--) SetScript(package, names[count], "Hide");
    SetScript(package, names[selected], "Show");
    return 1;
}

int HandlerCoopGameOptions::GetNextEntryInSequence(int *sequence, unsigned int count, int direction, int current) {
    if (!count || !sequence) return current;
    int last = count - 1;
    int index = last, first = 0, step = -1;
    if (direction < 0) {
        index = 0;
        first = last;
        step = 1;
    }
    int result = sequence[first];
    while (index >= 0 && index <= last) {
        int value = sequence[index];
        if (current == value) break;
        result = value;
        index += step;
    }
    return result;
}
