// AI-assisted GR8E69 reconstruction. See docs/research/frontend-menu-events.md.
#include "PackageHandlers.h"
#include "GameSettings.h"
#include "Objectives.h"
#include <stdio.h>

extern int g_bCoopMultiplayer;
extern unsigned int g_uSlotSelected, g_uSlotOffset;
extern const unsigned long SLOT0, SLOT1, SLOT2, SLOT3;
extern unsigned long hSlots[4], hDMSlots[4];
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
