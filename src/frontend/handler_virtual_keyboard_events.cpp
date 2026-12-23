// AI-assisted GR8E69 reconstruction; see docs/research/frontend-screens.md.
#include "PackageHandlers.h"
#include "Shell.h"
#include "GameSettings.h"
#include <stdio.h>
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
