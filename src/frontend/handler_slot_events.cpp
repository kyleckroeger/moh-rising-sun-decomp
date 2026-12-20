// AI-assisted GR8E69 reconstruction. See docs/research/frontend-menu-events.md.
#include "PackageHandlers.h"
#include "GameSettings.h"
#include <stdio.h>

extern int g_bCoopMultiplayer;
extern unsigned int g_uSlotSelected, g_uSlotOffset;
extern unsigned long hSlots[4], ONPUSH, PAD_UP, PAD_DOWN;
extern unsigned long popMessage asm("POP.3365");
extern int popGuard asm("_.tmp_8.3366");
extern unsigned long ACCEPT asm("ACCEPT.3346");
extern int ACCEPTGuard asm("_.tmp_0.3347");
extern unsigned long CANCEL asm("CANCEL.3348");
extern int CANCELGuard asm("_.tmp_1.3349");
extern unsigned long POP asm("POP.3350");
extern int POPGuard asm("_.tmp_2.3351");
extern unsigned long POPPING asm("POPPING.3352");
extern int POPPINGGuard asm("_.tmp_3.3353");
extern unsigned long CONFIRM_LOAD asm("CONFIRM_LOAD.3354");
extern int CONFIRM_LOADGuard asm("_.tmp_4.3355");
extern unsigned long PAD_ACCEPT asm("PAD_ACCEPT.3356");
extern int PAD_ACCEPTGuard asm("_.tmp_5.3357");
extern unsigned long SETUP_OVERWRITE asm("SETUP_OVERWRITE.3358");
extern int SETUP_OVERWRITEGuard asm("_.tmp_6.3359");
extern unsigned long INVALID_LOAD_MSG asm("INVALID_LOAD_MSG.3360");
extern int INVALID_LOAD_MSGGuard asm("_.tmp_7.3361");

int HandlerSaveSlotBase::HandleEvent(unsigned int event, FEObject *, unsigned long) {
    if (!ACCEPTGuard) {
        ACCEPT = FEHashUpper("Accept");
        ACCEPTGuard = 1;
    }
    if (!CANCELGuard) {
        CANCEL = FEHashUpper("Cancel");
        CANCELGuard = 1;
    }
    if (!POPGuard) {
        POP = FEHashUpper("Pop");
        POPGuard = 1;
    }
    if (!POPPINGGuard) {
        POPPING = FEHashUpper("Popping");
        POPPINGGuard = 1;
    }
    if (!CONFIRM_LOADGuard) {
        CONFIRM_LOAD = FEHashUpper("ConfirmLoad");
        CONFIRM_LOADGuard = 1;
    }
    if (!PAD_ACCEPTGuard) {
        PAD_ACCEPT = FEHashUpper("Pad_Accept");
        PAD_ACCEPTGuard = 1;
    }
    if (!SETUP_OVERWRITEGuard) {
        SETUP_OVERWRITE = FEHashUpper("Setup Overwrite");
        SETUP_OVERWRITEGuard = 1;
    }
    if (!INVALID_LOAD_MSGGuard) {
        INVALID_LOAD_MSG = FEHashUpper("Set InvalidLoad Text");
        INVALID_LOAD_MSGGuard = 1;
    }

    if (event == FEHashUpper("Save Game Setup")) Refresh();
    for (unsigned int i = 0; i < 4; ++i) {
        if (event == hSlots[i]) {
            g_uSlotSelected = i;
            return 0;
        }
    }
    if (event == SETUP_OVERWRITE) {
        int lang = GetCurrentLanguage();
        FEWideString *text = g_Shell.localizer->GetString("SAVEGAME_OVERWRITE_SLOT", lang);
        if (text) {
            char format[512], message[512];
            text->ConvertFromSpecial(format);
            sprintf(message, format, GetSelection() + 1);
            SetObjectString(package, "Overwrite Text", message);
        }
        return 0;
    }
    if (event == PAD_ACCEPT) {
        int player = g_bCoopMultiplayer || g_Shell.inCoop ? g_Shell.coopPausePlayer : 0;
        SSaveData *save = g_GameSettings.GetSaveData(GetSelection(), player);
        g_Shell.PlayShellSound((EShellSoundType)11);
        if (save->level && save->mission) {
            engine->RecordPackageMarker(package->name);
            engine->QueuePackageSwitch("ConfirmOverwriteSlot.fng", package);
            return 0;
        }
        OnAccept();
        Refresh();
        return 0;
    }
    if (event == ACCEPT) {
        int player = g_bCoopMultiplayer || g_Shell.inCoop ? g_Shell.coopPausePlayer : 0;
        SSaveData *save = g_GameSettings.GetSaveData(GetSelection(), player);
        if (save->level && save->mission) g_Shell.PlayShellSound((EShellSoundType)11);
        OnAccept();
        Refresh();
        return 0;
    }
    if (event == POPPING) {
        OnPop();
        return 0;
    }
    if (event == CANCEL) {
        OnCancel();
        QueueMessage(POP);
        return 0;
    }
    if (event == ONPUSH) {
        QueueMessage(hSlots[g_uSlotSelected]);
        Refresh();
        return 0;
    }
    if (event == PAD_UP) {
        if (g_uSlotSelected == 0) {
            if (g_uSlotOffset) {
                g_Shell.PlayShellSound((EShellSoundType)10);
                --g_uSlotOffset;
            }
        } else {
            g_Shell.PlayShellSound((EShellSoundType)10);
            --g_uSlotSelected;
        }
        Refresh();
        return 0;
    }
    if (event == PAD_DOWN) {
        if (g_uSlotSelected == 3) {
            if (g_uSlotOffset < 16) {
                g_Shell.PlayShellSound((EShellSoundType)10);
                ++g_uSlotOffset;
            }
        } else {
            g_Shell.PlayShellSound((EShellSoundType)10);
            ++g_uSlotSelected;
        }
        Refresh();
        return 0;
    }
    if (event == INVALID_LOAD_MSG) {
        FEWideString *text;
        if (g_Shell.inCoop || g_bCoopMultiplayer) {
            int lang = GetCurrentLanguage();
            text = g_Shell.localizer->GetString("INVALID_LOAD_MSG_COOP", lang);
        } else {
            int lang = GetCurrentLanguage();
            text = g_Shell.localizer->GetString("INVALID_LOAD_MSG_SINGLE", lang);
        }
        SetObjectString(package, "Invalid Load Text", text);
        return 0;
    }
    if (event == CONFIRM_LOAD) {
        int player = g_bCoopMultiplayer || g_Shell.inCoop ? g_Shell.coopPausePlayer : 0;
        SSaveData *save = g_GameSettings.GetSaveData(GetSelection(), player);
        if (save->mission && save->level) {
            if (!IsValidLoadGameType(save->mission)) {
                engine->QueuePackagePush("InvalidLoad.fng", package, 255);
                engine->QueuePackageUserTransfer(package, true, 255);
                engine->QueuePackagePop(package);
                return 0;
            } else if (save->level && save->mission) {
                engine->QueuePackagePush("ConfirmLoad.fng", package, 255);
                engine->QueuePackageUserTransfer(package, true, 255);
                engine->QueuePackagePop(package);
                return 0;
            }
        }
        return 0;
    }
    return -1;
}

void HandlerSaveSlotBase::Pop() {
    if (!popGuard) {
        unsigned long id = FEHashUpper("Pop");
        popMessage = id;
        popGuard = 1;
    }
    QueueMessage(popMessage);
}

int HandlerSaveSlotBase::GetSelection() const {
    return g_uSlotOffset + g_uSlotSelected;
}
