// AI-assisted GR8E69 reconstruction. See docs/research/handler-sounds.md.
#include "PackageHandlers.h"
#include "Shell.h"

// Each original file owns its cache words and first-use guards.
extern unsigned long sTypewriterPressed asm("sTypewriterPressed.3489");
extern int sTypewriterPressedGuard asm("_.tmp_0.3490");
extern unsigned long sTypewriterBack asm("sTypewriterBack.3491");
extern int sTypewriterBackGuard asm("_.tmp_1.3492");
extern unsigned long sTypewriterDone asm("sTypewriterDone.3493");
extern int sTypewriterDoneGuard asm("_.tmp_2.3494");
extern unsigned long sToggleOff asm("sToggleOff.3495");
extern int sToggleOffGuard asm("_.tmp_3.3496");
extern unsigned long sToggleOn asm("sToggleOn.3497");
extern int sToggleOnGuard asm("_.tmp_4.3498");
extern unsigned long sProjectorOn asm("sProjectorOn.3499");
extern int sProjectorOnGuard asm("_.tmp_5.3500");
extern unsigned long sProjectorScreenUp asm("sProjectorScreenUp.3501");
extern int sProjectorScreenUpGuard asm("_.tmp_6.3502");
extern unsigned long sCodeAccept asm("sCodeAccept.3503");
extern int sCodeAcceptGuard asm("_.tmp_7.3504");
extern unsigned long sCodeReject asm("sCodeReject.3505");
extern int sCodeRejectGuard asm("_.tmp_8.3506");
extern unsigned long sSliderUp asm("sSliderUp.3507");
extern int sSliderUpGuard asm("_.tmp_9.3508");
extern unsigned long sSliderDown asm("sSliderDown.3509");
extern int sSliderDownGuard asm("_.tmp_10.3510");
extern unsigned long sPaperPU asm("sPaperPU.3511");
extern int sPaperPUGuard asm("_.tmp_11.3512");
extern unsigned long sDrumBack asm("sDrumBack.3513");
extern int sDrumBackGuard asm("_.tmp_12.3514");
extern unsigned long sDrumMvmt asm("sDrumMvmt.3515");
extern int sDrumMvmtGuard asm("_.tmp_13.3516");
extern unsigned long sDrumSelect asm("sDrumSelect.3517");
extern int sDrumSelectGuard asm("_.tmp_14.3518");
extern unsigned long sCheckbox asm("sCheckbox.3519");
extern int sCheckboxGuard asm("_.tmp_15.3520");
extern unsigned long sPaperPULarge asm("sPaperPULarge.3521");
extern int sPaperPULargeGuard asm("_.tmp_16.3522");
extern unsigned long sButtonHighlighted asm("sButtonHighlighted.3523");
extern int sButtonHighlightedGuard asm("_.tmp_17.3524");
extern unsigned long sButtonPressed asm("sButtonPressed.3525");
extern int sButtonPressedGuard asm("_.tmp_18.3526");
extern unsigned long sButtonAccept asm("sButtonAccept.3527");
extern int sButtonAcceptGuard asm("_.tmp_19.3528");
extern unsigned long sPadBack asm("sPadBack.3529");
extern int sPadBackGuard asm("_.tmp_20.3530");

int PackageHandler::HandleSoundEvent(unsigned int event, FEObject *) {
    if (!sTypewriterPressedGuard) {
        sTypewriterPressed = FEHashUpper("TypeKey");
        sTypewriterPressedGuard = 1;
    }
    if (!sTypewriterBackGuard) {
        sTypewriterBack = FEHashUpper("TypeKeyBack");
        sTypewriterBackGuard = 1;
    }
    if (!sTypewriterDoneGuard) {
        sTypewriterDone = FEHashUpper("TypeKeyEnd");
        sTypewriterDoneGuard = 1;
    }
    if (!sToggleOffGuard) {
        sToggleOff = FEHashUpper("ToggleOff");
        sToggleOffGuard = 1;
    }
    if (!sToggleOnGuard) {
        sToggleOn = FEHashUpper("ToggleOn");
        sToggleOnGuard = 1;
    }
    if (!sProjectorOnGuard) {
        sProjectorOn = FEHashUpper("ProjectorOn");
        sProjectorOnGuard = 1;
    }
    if (!sProjectorScreenUpGuard) {
        sProjectorScreenUp = FEHashUpper("ProjectorScreenUp");
        sProjectorScreenUpGuard = 1;
    }
    if (!sCodeAcceptGuard) {
        sCodeAccept = FEHashUpper("CodeAccept");
        sCodeAcceptGuard = 1;
    }
    if (!sCodeRejectGuard) {
        sCodeReject = FEHashUpper("CodeReject");
        sCodeRejectGuard = 1;
    }
    if (!sSliderUpGuard) {
        sSliderUp = FEHashUpper("SliderUp");
        sSliderUpGuard = 1;
    }
    if (!sSliderDownGuard) {
        sSliderDown = FEHashUpper("SliderDown");
        sSliderDownGuard = 1;
    }
    if (!sPaperPUGuard) {
        sPaperPU = FEHashUpper("PaperPU");
        sPaperPUGuard = 1;
    }
    if (!sDrumBackGuard) {
        sDrumBack = FEHashUpper("DrumBack");
        sDrumBackGuard = 1;
    }
    if (!sDrumMvmtGuard) {
        sDrumMvmt = FEHashUpper("DrumMvmt");
        sDrumMvmtGuard = 1;
    }
    if (!sDrumSelectGuard) {
        sDrumSelect = FEHashUpper("DrumSelect");
        sDrumSelectGuard = 1;
    }
    if (!sCheckboxGuard) {
        sCheckbox = FEHashUpper("Checkbox");
        sCheckboxGuard = 1;
    }
    if (!sPaperPULargeGuard) {
        sPaperPULarge = FEHashUpper("PaperPULarge");
        sPaperPULargeGuard = 1;
    }
    if (!sButtonHighlightedGuard) {
        sButtonHighlighted = FEHashUpper("Button_Highlight");
        sButtonHighlightedGuard = 1;
    }
    if (!sButtonPressedGuard) {
        sButtonPressed = FEHashUpper("Button_Pressed");
        sButtonPressedGuard = 1;
    }
    if (!sButtonAcceptGuard) {
        sButtonAccept = FEHashUpper("Button_Accept");
        sButtonAcceptGuard = 1;
    }
    if (!sPadBackGuard) {
        sPadBack = FEHashUpper("Pad_Back");
        sPadBackGuard = 1;
    }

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
