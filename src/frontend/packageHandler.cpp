// packageHandler.cpp: what the shell screens' handlers share. This part has the sounds and the screen's strings and
// buttons. Strings of functions the original linker dropped lie between the parts' own, so the file stays in parts. The
// list functions stay apart too, because SetGroupShowOnly at the end of the file shares their Show and Hide strings.
// packageHandlerMovies.cpp and packageHandlerEvents.cpp have the longest of the other runs.
// See docs/Frontend.md, docs/research/handler-sounds.md and docs/research/frontend-screens.md.
#include "FEString.h"
#include "FEGroup.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "FEImage.h"
#include <string.h>
#include "FEngine.h"
#include "FEScript.h"
#include "ShellManager.h"
#include "PackageHandlers.h"

void DebugMsg(const char *, ...);

PackageHandler::~PackageHandler() {}

int PackageHandler::Init(const char *packageName) {
    strcpy(name, packageName);
    return 0;
}

int PackageHandler::HandleSoundEvent(unsigned int event, FEObject *) {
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
    static unsigned long sButtonPressed = FEHashUpper("Button_Pressed");
    static unsigned long sButtonAccept = FEHashUpper("Button_Accept");
    static unsigned long sPadBack = FEHashUpper("Pad_Back");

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
    else if (event == sDrumBack || event == sPadBack)
        g_Shell.PlayShellSound((EShellSoundType)9);
    else if (event == sDrumMvmt || event == sButtonHighlighted)
        g_Shell.PlayShellSound((EShellSoundType)10);
    else if (event == sDrumSelect || event == sButtonPressed || event == sButtonAccept)
        g_Shell.PlayShellSound((EShellSoundType)11);
    else if (event == sCheckbox)
        g_Shell.PlayShellSound((EShellSoundType)12);
    else if (event == sPaperPULarge)
        g_Shell.PlayShellSound((EShellSoundType)13);
    return 0;
}

void PackageHandler::SetObjectString(FEPackage *package, const char *name, const char *value) {
    FEString *object = (FEString *)package->FindObjectByName(name);
    if (!object) DebugMsg("Unmatched Feng object:%s", name);
    else {
        object->text = value;
        object->flags |= 0x400000;
    }
}

void PackageHandler::SetObjectString(FEPackage *package, const char *name, FEWideString *value) {
    FEString *object = (FEString *)package->FindObjectByName(name);
    if (!object) DebugMsg("Unmatched Feng object:%s", name);
    else {
        object->text = value->text;
        object->flags |= 0x400000;
    }
}

void PackageHandler::SetObjectString(FEPackage *package, const char *name, const wchar_t *value) {
    FEString *object = (FEString *)package->FindObjectByName(name);
    if (!object) DebugMsg("Unmatched Feng object:%s", name);
    else {
        object->text = (const short *)value;
        object->flags |= 0x400000;
    }
}

void PackageHandler::EnableButton(FEObject *object) { ((FEString *)object)->flags &= ~0x04000000; }
void PackageHandler::DisableButton(FEObject *object) { ((FEString *)object)->flags |= 0x04000000; }
void PackageHandler::EnableButton(FEPackage *package, const char *name) {
    FEObject *object = package->FindObjectByName(name);
    if (!object) DebugMsg("Unmatched Feng object:%s", name);
    else EnableButton(object);
}
void PackageHandler::DisableButton(FEPackage *package, const char *name) {
    FEObject *object = package->FindObjectByName(name);
    if (!object) DebugMsg("Unmatched Feng object:%s", name);
    else DisableButton(object);
}
