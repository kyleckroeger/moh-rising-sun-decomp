// AI-assisted GR8E69 reconstruction. See docs/research/frontend-save-handlers.md.
// HandlerSaveSlotBase, the save slot screens: construction and navigation; see docs/Frontend.md.
// AI-assisted GR8E69 reconstruction. See docs/research/frontend-menu-events.md.
// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#pragma implementation "HandlerSaveSlotBase.h"
#include "FEString.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "GameSettings.h"
#include "Objectives.h"
#include <stdio.h>
#include <string.h>
#include "PackageHandlers.h"
#include "GameSettingsViews.h"
#include "PauseMenu.h"

static const unsigned long SLOT0 = FEHashUpper("Slot0");
static const unsigned long SLOT1 = FEHashUpper("Slot1");
static const unsigned long SLOT2 = FEHashUpper("Slot2");
static const unsigned long SLOT3 = FEHashUpper("Slot3");
static const unsigned long SLOT4 = FEHashUpper("Slot4");
static const unsigned long DMSLOT0 = FEHashUpper("DMSlot0");
static const unsigned long DMSLOT1 = FEHashUpper("DMSlot1");
static const unsigned long DMSLOT2 = FEHashUpper("DMSlot2");
static const unsigned long DMSLOT3 = FEHashUpper("DMSlot3");
static const unsigned long DMSLOT4 = FEHashUpper("DMSlot4");
static unsigned long hSlots[4] = {SLOT0, SLOT1, SLOT2, SLOT3};
static unsigned long hDMSlots[4] = {DMSLOT0, DMSLOT1, DMSLOT2, DMSLOT3};
static const unsigned long ID = FEHashUpper("ID");
static const unsigned long LEVEL = FEHashUpper("Level");
static const unsigned long SAVEPOINT = FEHashUpper("Savepoint");
static const unsigned long DATE = FEHashUpper("Date");
static const unsigned long BUTTON_PRESSED = FEHashUpper("Button_Pressed");
static const unsigned long PAD_UP = FEHashUpper("Pad_Up");
static const unsigned long PAD_DOWN = FEHashUpper("Pad_Down");
static const unsigned long ONPUSH = FEHashUpper("OnPush");

static unsigned int g_uSlotSelected = 0;
static unsigned int g_uSlotOffset = 0;

void EmitNumber(char *&dest, unsigned int value, bool pad) {
    // The observed callers pass timestamp fields. The largest is a 16-bit year.
    char text[8];
    if (!value) {
        if (pad) sprintf(text, "00");
        else sprintf(text, "0");
    } else if (pad) sprintf(text, "%02d", value);
    else sprintf(text, "%d", value);
    for (unsigned int i = 0; i < strlen(text); ++i)
        *dest++ = text[i];
}

char *ToString(const Timestamp &stamp) {
    static char out[256];
    const char *format = g_pPopUpMessageHandler->tables[0].GetString(1118);
    char *dest = out;
    for (; *format; ++format) {
        if (*format == '%') {
            ++format;
            if (*format == '%') {
                *dest++ = *format;
                continue;
            }
            bool pad = false;
            if (*format == '0') {
                pad = true;
                ++format;
            }
            switch (*format) {
            case 'y': EmitNumber(dest, stamp.year, pad); break;
            case 'd': EmitNumber(dest, stamp.day, pad); break;
            case 'H': EmitNumber(dest, stamp.hour, pad); break;
            case 'm': EmitNumber(dest, stamp.minute, pad); break;
            case 's': EmitNumber(dest, stamp.second, pad); break;
            case 'k': EmitNumber(dest, stamp.hour + 1, pad); break;
            case 'h': {
                unsigned int hour = stamp.hour + 1;
                if (hour > 12) hour -= 12;
                EmitNumber(dest, hour, pad);
                break;
            }
            case 'K': {
                unsigned int hour = stamp.hour;
                if (hour > 12) hour -= 12;
                if (hour == 0) hour = 12;
                EmitNumber(dest, hour, pad);
                break;
            }
            case 'M': {
                int index;
                switch (stamp.month) {
                case 1: index = 1121; break;
                case 2: index = 1122; break;
                case 3: index = 1123; break;
                case 4: index = 1124; break;
                case 5: index = 1125; break;
                case 6: index = 1126; break;
                case 7: index = 1127; break;
                case 8: index = 1128; break;
                case 9: index = 1129; break;
                case 10: index = 1130; break;
                case 11: index = 1131; break;
                case 12: index = 1132; break;
                default: index = 1115; break;
                }
                const char *month = g_pPopUpMessageHandler->tables[0].GetString(index);
                for (unsigned int i = 0; i < strlen(month); ++i)
                    *dest++ = month[i];
                break;
            }
            case 'a': {
                int index = stamp.hour > 11 ? 1120 : 1119;
                const char *period = g_pPopUpMessageHandler->tables[0].GetString(index);
                for (unsigned int i = 0; i < strlen(period); ++i)
                    *dest++ = period[i];
                break;
            }
            default: *dest++ = *format; break;
            }
        } else *dest++ = *format;
    }
    *dest = 0;
    return out;
}

void HandlerSaveSlotBase::Push(const char *name) { g_Shell.Push(name); }
void HandlerSaveSlotBase::Swap(const char *name, FEPackage *package) { g_Shell.Swap(name, package); }
HandlerSaveSlotBase::HandlerSaveSlotBase() {}
HandlerSaveSlotBase::~HandlerSaveSlotBase() {}

extern int g_bCoopMultiplayer;

int HandlerSaveSlotBase::HandleEvent(unsigned int event, FEObject *, unsigned long) {
    static unsigned long ACCEPT = FEHashUpper("Accept");
    static unsigned long CANCEL = FEHashUpper("Cancel");
    static unsigned long POP = FEHashUpper("Pop");
    static unsigned long POPPING = FEHashUpper("Popping");
    static unsigned long CONFIRM_LOAD = FEHashUpper("ConfirmLoad");
    static unsigned long PAD_ACCEPT = FEHashUpper("Pad_Accept");
    static unsigned long SETUP_OVERWRITE = FEHashUpper("Setup Overwrite");
    static unsigned long INVALID_LOAD_MSG = FEHashUpper("Set InvalidLoad Text");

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
    static unsigned long POP = FEHashUpper("Pop");
    QueueMessage(POP);
}

int HandlerSaveSlotBase::GetSelection() const {
    return g_uSlotOffset + g_uSlotSelected;
}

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
        static unsigned long EMPTY = FEHashUpper("Empty");
        QueueMessage(EMPTY);
    } else {
        static unsigned long NOTEMPTY = FEHashUpper("Not Empty");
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

int HandlerSaveSlotBase::HandleSoundEvent(unsigned int event, FEObject *) {
    static unsigned long sDRUMBACK = FEHashUpper("DrumBack");
    static unsigned long sHIGHLIGHT = FEHashUpper("Button_Highlight");
    static unsigned long sPADBACK = FEHashUpper("Pad_Back");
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


