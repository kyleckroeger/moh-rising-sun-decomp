// AI-assisted GR8E69 reconstruction. See docs/research/handler-sounds.md.
#include "PackageHandlers.h"
#include "Shell.h"

// Each original file owns its cache words and first-use guards.
extern unsigned long sTypewriterPressed asm("sTypewriterPressed.3299");
extern int sTypewriterPressedGuard asm("_.tmp_4.3300");
extern unsigned long sTypewriterBack asm("sTypewriterBack.3301");
extern int sTypewriterBackGuard asm("_.tmp_5.3302");
extern unsigned long sTypewriterDone asm("sTypewriterDone.3303");
extern int sTypewriterDoneGuard asm("_.tmp_6.3304");
extern unsigned long sToggleOff asm("sToggleOff.3305");
extern int sToggleOffGuard asm("_.tmp_7.3306");
extern unsigned long sToggleOn asm("sToggleOn.3307");
extern int sToggleOnGuard asm("_.tmp_8.3308");
extern unsigned long sProjectorOn asm("sProjectorOn.3309");
extern int sProjectorOnGuard asm("_.tmp_9.3310");
extern unsigned long sProjectorScreenUp asm("sProjectorScreenUp.3311");
extern int sProjectorScreenUpGuard asm("_.tmp_10.3312");
extern unsigned long sCodeAccept asm("sCodeAccept.3313");
extern int sCodeAcceptGuard asm("_.tmp_11.3314");
extern unsigned long sCodeReject asm("sCodeReject.3315");
extern int sCodeRejectGuard asm("_.tmp_12.3316");
extern unsigned long sSliderUp asm("sSliderUp.3317");
extern int sSliderUpGuard asm("_.tmp_13.3318");
extern unsigned long sSliderDown asm("sSliderDown.3319");
extern int sSliderDownGuard asm("_.tmp_14.3320");
extern unsigned long sPaperPU asm("sPaperPU.3321");
extern int sPaperPUGuard asm("_.tmp_15.3322");
extern unsigned long sDrumBack asm("sDrumBack.3323");
extern int sDrumBackGuard asm("_.tmp_16.3324");
extern unsigned long sDrumMvmt asm("sDrumMvmt.3325");
extern int sDrumMvmtGuard asm("_.tmp_17.3326");
extern unsigned long sDrumSelect asm("sDrumSelect.3327");
extern int sDrumSelectGuard asm("_.tmp_18.3328");
extern unsigned long sCheckbox asm("sCheckbox.3329");
extern int sCheckboxGuard asm("_.tmp_19.3330");
extern unsigned long sPaperPULarge asm("sPaperPULarge.3331");
extern int sPaperPULargeGuard asm("_.tmp_20.3332");
extern unsigned long sButtonHighlighted asm("sButtonHighlighted.3333");
extern int sButtonHighlightedGuard asm("_.tmp_21.3334");
extern unsigned long sButtonPressed asm("sButtonPressed.3335");
extern int sButtonPressedGuard asm("_.tmp_22.3336");

int HandlerVirtualKeyboard::HandleSoundEvent(unsigned int event, FEObject *) {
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
        sButtonPressed = FEHashUpper("Button_Accept");
        sButtonPressedGuard = 1;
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
