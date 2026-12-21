// AI-assisted GR8E69 reconstruction. See docs/research/frontend-menu-events.md.
#include "PackageHandlers.h"
#include "GameSettings.h"
#include "Objectives.h"
#include <stdio.h>
#include <string.h>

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

extern const unsigned long SLOT0, SLOT1, SLOT2, SLOT3;
extern unsigned long hDMSlots[4];
extern const unsigned long ID, LEVEL, SAVEPOINT, DATE;
char *ToString(const Timestamp &);
extern unsigned long EMPTY asm("EMPTY.3373");
extern int EMPTYGuard asm("_.tmp_9.3374");
extern unsigned long NOTEMPTY asm("NOTEMPTY.3375");
extern int NOTEMPTYGuard asm("_.tmp_10.3376");

void HandlerSaveSlotBase::Refresh() {
    unsigned int offset = g_uSlotOffset;
    char number[8];
    sprintf(number, "%2d", offset + 1);
    SetGroupString(SLOT0, ID, number);
    sprintf(number, "%2d", offset + 2);
    SetGroupString(SLOT1, ID, number);
    sprintf(number, "%2d", offset + 3);
    SetGroupString(SLOT2, ID, number);
    sprintf(number, "%2d", offset + 4);
    SetGroupString(SLOT3, ID, number);

    ShellManager &manager = g_Shell;
    for (unsigned int i = 0; i < 4; ++i) {
        int player = g_bCoopMultiplayer || manager.inCoop ? manager.coopPausePlayer : 0;
        SSaveData *save = g_GameSettings.GetSaveData(i + offset, player);
        int point = save->savePointID;
        int levelLabel = 0, pointLabel = 0;
        switch ((unsigned int)save->level) {
        case 1:
            levelLabel = 1082;
            if (point == 1) pointLabel = 1083;
            break;
        case 2:
            levelLabel = 1084;
            if (point == 1) pointLabel = 1085;
            else if (point == 2) pointLabel = 1086;
            break;
        case 3:
            levelLabel = 1087;
            if (point == 2) pointLabel = 1088;
            else if (point == 3) pointLabel = 1089;
            else if (point == 4) pointLabel = 1090;
            else if (point == 5) pointLabel = 1091;
            else if (point == 6) pointLabel = 1092;
            else if (point == 7) pointLabel = 1093;
            break;
        case 4:
            levelLabel = 1094;
            if (point == 1) pointLabel = 1095;
            else if (point == 4) pointLabel = 1096;
            else if (point == 6) pointLabel = 1097;
            break;
        case 5:
            levelLabel = 1098;
            if (point == 1) pointLabel = 1099;
            else if (point == 2) pointLabel = 1100;
            else if (point == 3) pointLabel = 1101;
            break;
        case 7:
            levelLabel = 1102;
            if (point == 1) pointLabel = 1103;
            else if (point == 2) pointLabel = 1104;
            else if (point == 3) pointLabel = 1105;
            else if (point == 4) pointLabel = 1106;
            break;
        case 8:
            levelLabel = 1107;
            if (point == 1) pointLabel = 1108;
            else if (point == 3) pointLabel = 1109;
            else if (point == 4) pointLabel = 1110;
            break;
        case 9:
            levelLabel = 1111;
            if (point == 1) pointLabel = 1112;
            else if (point == 2) pointLabel = 1113;
            else if (point == 3) pointLabel = 1114;
            break;
        }

        const char *level = "", *description = "", *date = "";
        if (levelLabel) {
            level = g_pPopUpMessageHandler->tables[0].GetString(levelLabel);
            description = g_pPopUpMessageHandler->tables[0].GetString(pointLabel);
            date = ToString(save->saveTime);
        } else description = g_pPopUpMessageHandler->tables[0].GetString(1117);
        unsigned long group = hSlots[i];
        SetGroupString(group, LEVEL, level);
        SetGroupString(group, SAVEPOINT, description);
        SetGroupString(group, DATE, date);
        if (save->mission != 5) SetScript(package, hDMSlots[i], "Hidden");
        else if (g_uSlotSelected == i) SetScript(package, hDMSlots[i], "Highlighted");
        else SetScript(package, hDMSlots[i], "Init");
        if (!g_uSlotOffset) SetScript(package, "arrow_up", "Hidden");
        else SetScript(package, "arrow_up", "Init");
        if (g_uSlotOffset == 16) SetScript(package, "arrow_down", "Hidden");
        else SetScript(package, "arrow_down", "Init");
    }

    int empty = 1;
    for (unsigned int i = 0; i < 20; ++i) {
        int player = g_bCoopMultiplayer || g_Shell.inCoop ? g_Shell.coopPausePlayer : 0;
        SSaveData *save = g_GameSettings.GetSaveData(i, player);
        if (save->mission && save->level) empty = 0;
    }
    if (empty) {
        if (!EMPTYGuard) {
            unsigned long id = FEHashUpper("Empty");
            EMPTY = id;
            EMPTYGuard = 1;
        }
        QueueMessage(EMPTY);
    } else {
        if (!NOTEMPTYGuard) {
            unsigned long id = FEHashUpper("Not Empty");
            NOTEMPTY = id;
            NOTEMPTYGuard = 1;
        }
        QueueMessage(NOTEMPTY);
    }
}

int HandlerSaveSlotBase::IsValidLoadGameType(int mission) {
    int isShellLevel = 0;
    if (g_GameSettings.profile->saveData.mission == 1) isShellLevel = g_GameSettings.profile->saveData.level == 16;
    int coop;
    if (isShellLevel) coop = g_Shell.inCoop;
    else coop = g_bCoopMultiplayer;
    if (mission == 1 && !coop) return 1;
    if (mission == 5 && coop) return 1;
    return 0;
}

extern unsigned long sDRUMBACK asm("sDRUMBACK.3383");
extern int sDRUMBACKGuard asm("_.tmp_11.3384");
extern unsigned long sHIGHLIGHT asm("sHIGHLIGHT.3385");
extern int sHIGHLIGHTGuard asm("_.tmp_12.3386");
extern unsigned long sPADBACK asm("sPADBACK.3387");
extern int sPADBACKGuard asm("_.tmp_13.3388");

int HandlerSaveSlotBase::HandleSoundEvent(unsigned int event, FEObject *) {
    if (!sDRUMBACKGuard) {
        unsigned long id = FEHashUpper("DrumBack");
        sDRUMBACK = id;
        sDRUMBACKGuard = 1;
    }
    if (!sHIGHLIGHTGuard) {
        sHIGHLIGHT = FEHashUpper("Button_Highlight");
        sHIGHLIGHTGuard = 1;
    }
    if (!sPADBACKGuard) {
        sPADBACK = FEHashUpper("Pad_Back");
        sPADBACKGuard = 1;
    }
    if (event == sDRUMBACK || event == sPADBACK) {
        g_Shell.PlayShellSound((EShellSoundType)9);
    } else if (!strcasecmp(package->name, "ConfirmOverwriteSlot.fng")) {
        if (event == sHIGHLIGHT)
            g_Shell.PlayShellSound((EShellSoundType)10);
    } else if (!strcasecmp(package->name, "InvalidLoad.fng")) {
        g_Shell.PlayShellSound((EShellSoundType)10);
    } else if (!strcasecmp(package->name, "ConfirmLoad.fng")) {
        g_Shell.PlayShellSound((EShellSoundType)10);
    }
    return 0;
}
