// AI-assisted GR8E69 reconstruction. See docs/research/frontend-menu-events.md.
#include "PackageHandlers.h"
#include "GameSettings.h"
int HandlerMPGameGlobalOptions::Init(const char *name) {
    SPlayerProfile *profile = g_GameSettings.GetProfile(0);
    FEStringObject *object = (FEStringObject *)package->FindObjectByName("ProfileName");
    object->text = profile->name;
    object->flags |= 0x400000;
    character = profile->unknown_c4e5;
    SetObjectListIndex("Character", character + 1);
    SetObjectListIndex("CharPic", character + 1);
    HandlerMPGameOptions::Init(name);
    return 0;
}

static const char padBack[12] __attribute__((section(".rodata.padBack"))) = "Pad_Back";
static const char padLeft[12] __attribute__((section(".rodata.padLeft"))) = "Pad_Left";
static const char padRight[12] __attribute__((section(".rodata.padRight"))) = "Pad_Right";

int HandlerMPGameGlobalOptions::HandleEvent(unsigned int event, FEObject *, unsigned long value) {
    int direction = 0;
    if (event == FEHashUpper("Save Profile")) {
        SPlayerProfile *profile = g_GameSettings.GetProfile(0);
        profile->unknown_c4e4b = g_GameSettings.profile->friendlyFire;
        profile->unknown_c4e4a = g_GameSettings.profile->teams;
        profile->unknown_c4e6 = g_GameSettings.profile->players[0].scoreLimit;
        profile->unknown_c4e5 = character;
        profile->unknown_c4e4 = g_GameSettings.profile->players[0].unknown_0;
        profile->unknown_c4e3b = g_GameSettings.profile->unknown_3201c[1];
        engine->QueueMessage(FEHashUpper("Launch Global Options"), 0, package, (FEObject *)-3, 0);
    } else if (event == FEHashUpper(padBack)) {
        engine->QueueMessage(FEHashUpper("Launch Global Options"), 0, package, (FEObject *)-3, 0);
    } else {
        if (event == FEHashUpper(padLeft)) {
            direction = -1;
        } else if (event == FEHashUpper(padRight)) {
            direction = 1;
        }
        if (direction) {
            FEObject *button = package->currentButton;
            if (button->hash == FEHashUpper("CharacterSelectionButton")) {
                if (direction > 0) {
                    SetNextObjectListIndex("Character");
                    HandlerMPBots::ValidateSkin("Character", -1, this, 1);
                } else {
                    SetPrevObjectListIndex("Character");
                    HandlerMPBots::ValidateSkin("Character", -1, this, -1);
                }
                SetObjectListIndex("CharPic", GetObjectListIndex("Character"));
                character = GetObjectListIndex("Character") - 1;
                g_Shell.PlayShellSound((EShellSoundType)1);
            } else HandlerMPGameOptions::HandleEvent(event, button, value);
        }
    }
    return 0;
}
