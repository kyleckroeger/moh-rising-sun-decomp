// AI-assisted GR8E69 reconstruction; see docs/research/frontend-screens.md.
// HandlerVirtualKeyboard, the on-screen keyboard: editing its string; see docs/Frontend.md.
// AI-assisted GR8E69 reconstruction. See docs/research/handler-sounds.md.
#include "FEString.h"
#include "profile.h"
#include <map>
#include "FESimpleImage.h"
#include "PackageHandlers.h"
#include "Shell.h"
#include "GameSettings.h"
#include <stdio.h>
#include "GameSettingsViews.h"
#include "PauseMenu.h"
#include <string.h>

int HandlerVirtualKeyboard::HandleEvent(unsigned int event, FEObject *object, unsigned long) {
    static unsigned int sKeyPressed = FEHashUpper("Key Pressed");
    static unsigned int sSend = FEHashUpper("SEND");
    static unsigned int sBack = FEHashUpper("BACKSPACE");
    static unsigned int sSetup = FEHashUpper("Text Entry Setup");
    char *text = GetMyString();
    if (event == FEHashUpper("Clear String Field")) ClearStringField();
    else if (event == sKeyPressed) {
        // The concrete keyboard handlers share this observed +0x50 cursor field.
        int &cursor = *(int *)((char *)this + 0x50);
        if (!cursor) { ClearStringField(); cursor = 1; }
        if (object->hash == sBack) RemovePreviousLetter(text);
        else AddLetterToString(text, object->name[0]);
    } else if (event != sSetup && event == FEHashUpper("Clear Profile Name")) *text = 0;
    int i = 0;
    bool ended = false;
    char letter[2] = {0, 0};
    for (; i < GetStringLength(); ++i) {
        if (!ended && text[i]) letter[0] = text[i];
        else {
            letter[0] = ' ';
            ended = true;
        }
        char name[16];
        sprintf(name, "Letter%d", i);
        SetObjectString(package, name, letter);
    }
    return 0;
}

void HandlerVirtualKeyboard::ClearStringField() {
    char *string = GetMyString();
    memset(string, 0, GetStringLength());
}
void HandlerVirtualKeyboard::AddLetterToString(char *string, char letter) {
    int length = strlen(string);
    if (length < GetStringLength() - 1) {
        string[length] = letter;
        string[length + 1] = 0;
        g_Shell.PlayShellSound((EShellSoundType)14);
    }
}
void HandlerVirtualKeyboard::RemovePreviousLetter(char *string) {
    int length = strlen(string);
    if (length > 0) {
        g_Shell.PlayShellSound((EShellSoundType)15);
        string[length - 1] = 0;
    }
}

int HandlerVirtualKeyboard::HandleSoundEvent(unsigned int event, FEObject *) {
    static unsigned long sTypewriterPressed = FEHashUpper("TypeKey");
    static unsigned long sTypewriterBack = FEHashUpper("TypeKeyBack");
    static unsigned long sTypewriterDone = FEHashUpper("TypeKeyEnd");
    static unsigned long sToggleOff = FEHashUpper("ToggleOff");
    static unsigned long sToggleOn = FEHashUpper("ToggleOn");
    static unsigned long sProjectorOn = FEHashUpper("ProjectorOn");
    static unsigned long sProjectorScreenUp = FEHashUpper("ProjectorScreenUp");
    static unsigned long sCodeAccept = FEHashUpper("CodeAccept");
    static unsigned long sCodeReject = FEHashUpper("CodeReject");
    static unsigned long sSliderUp = FEHashUpper("SliderUp");
    static unsigned long sSliderDown = FEHashUpper("SliderDown");
    static unsigned long sPaperPU = FEHashUpper("PaperPU");
    static unsigned long sDrumBack = FEHashUpper("DrumBack");
    static unsigned long sDrumMvmt = FEHashUpper("DrumMvmt");
    static unsigned long sDrumSelect = FEHashUpper("DrumSelect");
    static unsigned long sCheckbox = FEHashUpper("Checkbox");
    static unsigned long sPaperPULarge = FEHashUpper("PaperPULarge");
    static unsigned long sButtonHighlighted = FEHashUpper("Button_Highlight");
    static unsigned long sButtonPressed = FEHashUpper("Button_Accept");

    if (event == sTypewriterPressed)
        g_Shell.PlayShellSound((EShellSoundType)14);
    else if (event == sTypewriterBack)
        g_Shell.PlayShellSound((EShellSoundType)15);
    else if (event == sTypewriterDone)
        g_Shell.PlayShellSound((EShellSoundType)16);
    else if (event == sToggleOff)
        g_Shell.PlayShellSound((EShellSoundType)0);
    else if (event == sToggleOn)
        g_Shell.PlayShellSound((EShellSoundType)1);
    else if (event == sProjectorOn)
        g_Shell.PlayShellSound((EShellSoundType)2);
    else if (event == sProjectorScreenUp)
        g_Shell.PlayShellSound((EShellSoundType)3);
    else if (event == sCodeAccept)
        g_Shell.PlayShellSound((EShellSoundType)4);
    else if (event == sCodeReject)
        g_Shell.PlayShellSound((EShellSoundType)5);
    else if (event == sSliderUp)
        g_Shell.PlayShellSound((EShellSoundType)6);
    else if (event == sSliderDown)
        g_Shell.PlayShellSound((EShellSoundType)7);
    else if (event == sPaperPU)
        g_Shell.PlayShellSound((EShellSoundType)8);
    else if (event == sDrumBack)
        g_Shell.PlayShellSound((EShellSoundType)9);
    else if (event == sDrumMvmt || event == sButtonHighlighted)
        g_Shell.PlayShellSound((EShellSoundType)10);
    else if (event == sDrumSelect || event == sButtonPressed)
        return 0; // The keyboard consumes both selection events silently.
    else if (event == sCheckbox)
        g_Shell.PlayShellSound((EShellSoundType)12);
    else if (event == sPaperPULarge)
        g_Shell.PlayShellSound((EShellSoundType)13);
    return 0;
}
