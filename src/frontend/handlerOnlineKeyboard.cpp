// HandlerOnlineKeyboard, the online name keyboard; see docs/Frontend.md.
#include "FEString.h"
#include "profile.h"
#include <map>
#include "FESimpleImage.h"
#include "PackageHandlers.h"
#include <string.h>

int HandlerOnlineKeyboard::HandleEvent(unsigned int event, FEObject *object, unsigned long param) {
    if (event == FEHashUpper("Text Entry Done")) {
        ShellManager *shellManager = &g_Shell;
        if (!shellManager->keyboardAllowsEmpty) {
            if (strlen(text)) {
                shellManager->SetKeyboardString(text);
                engine->QueueMessage(FEHashUpper("Text Validated"), 0, package, (FEObject *)-3, 0);
                shellManager->PlayShellSound((EShellSoundType)4);
            } else {
                shellManager->PlayShellSound((EShellSoundType)5);
            }
        } else {
            shellManager->SetKeyboardString(text);
            engine->QueueMessage(FEHashUpper("Text Validated"), 0, package, (FEObject *)-3, 0);
            shellManager->PlayShellSound((EShellSoundType)4);
        }
    } else if (event == FEHashUpper("Text Entry Setup")) {
        ShellManager *shellManager = &g_Shell;
        char *dest = text;
        strncpy(dest, shellManager->keyboardString, GetStringLength());
        cursor = 1;
    }
    HandlerVirtualKeyboard::HandleEvent(event, object, param);
    return 0;
}
char *HandlerOnlineKeyboard::GetMyString() { return text; }
int HandlerOnlineKeyboard::GetStringLength() { return 17; }
