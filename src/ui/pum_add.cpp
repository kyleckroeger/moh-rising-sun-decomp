// AI-assisted GR8E69 reconstruction. See docs/research/frontend-popup-display.md.
#include "Objectives.h"
#include "Screen.h"
#include "GameSettings.h"
#include <string.h>

extern int g_NumPlayers, g_bInMultiplayerMode, g_bCoopMultiplayer;
extern int lastUsedSlotOnTop asm("lastUsedSlotOnTop.8031");
extern char lastString[60] asm("lastString.8032");

void PopUpMessageHandler::AddPopUpMessage(char *text, unsigned char placement, unsigned short x,
                                        unsigned short y, unsigned char property, float time,
                                        unsigned char size, unsigned char r, unsigned char g,
                                        unsigned char b, unsigned char alpha, int viewport, short id) {
    if (placement == 4 && !strncmp(lastString, text, 59) && lastUsedSlotOnTop >= 0) {
        char *existing = popups[placement][lastUsedSlotOnTop].GetString();
        if (existing && *existing) {
            popups[placement][lastUsedSlotOnTop].Set_onScreenTime(time);
            return;
        }
    }
    short slot = CheckForEmptySlot(placement);
    if (placement == 4) {
        lastUsedSlotOnTop = slot;
        if (strlen(text) > 59) text[59] = 0;
        strncpy(lastString, text, 60);
    }
    if (slot == -1) return;
    UpdateScroll(placement, viewport);
    if ((g_bInMultiplayerMode || g_bCoopMultiplayer) && viewport < 0) time *= g_NumPlayers;
    popups[placement][slot].SetString(text);
    popups[placement][slot].Set_placement(placement);
    popups[placement][slot].Set_rgba(r, g, b, alpha);
    popups[placement][slot].Set_viewportID(viewport);
    popups[placement][slot].Set_messageID(id);
    switch (placement) {
    case 0:
        popups[placement][slot].Set_screenLocs((int)(CScreen::m_sWidthScale * 320.0f),
                                                (int)(CScreen::m_sHeightScale * 144.0f));
        popups[placement][slot].Set_top((int)(CScreen::m_sHeightScale * 144.0f));
        popups[placement][slot].Set_bottom((int)(CScreen::m_sHeightScale * 120.0f));
        popups[placement][slot].Set_placement(0);
        break;
    case 1: {
        PopUpMessage &message = popups[placement][slot];
        message.Set_screenLocs((int)(CScreen::m_sWidthScale * 93.0),
                               (int)(CScreen::m_sHeightScale * 401.0));
        int top;
        if (g_bCoopMultiplayer && !(g_GameSettings.profile->field_32074 & 0x10000000))
            top = (int)(CScreen::m_sHeightScale * 412.0);
        else top = (int)(CScreen::m_sHeightScale * 401.0);
        message.Set_top(top);
        popups[placement][slot].Set_bottom((int)(CScreen::m_sHeightScale * 425.0));
        popups[placement][slot].Set_placement(1);
        break;
    }
    case 2:
        popups[placement][slot].Set_screenLocs((int)(CScreen::m_sWidthScale * 128.0f),
                                                (int)(CScreen::m_sHeightScale * 296.0f));
        popups[placement][slot].Set_top((int)(CScreen::m_sHeightScale * 296.0f));
        popups[placement][slot].Set_bottom((int)(CScreen::m_sHeightScale * 320.0f));
        popups[placement][slot].Set_placement(2);
        break;
    case 3:
        popups[placement][slot].Set_screenLocs(x, y);
        break;
    case 4: {
        int offset = 2;
        popups[placement][slot].Set_screenLocs((int)(CScreen::m_sWidthScale * 320.0f),
                                                (int)(CScreen::m_sHeightScale * (offset + 1.0)));
        popups[placement][slot].Set_top((int)(CScreen::m_sHeightScale * (offset + 1.0)));
        popups[placement][slot].Set_bottom((int)(CScreen::m_sHeightScale * 89.0));
        popups[placement][slot].Set_placement(4);
        break;
    }
    default: {
        int offset = 2;
        popups[placement][slot].Set_screenLocs((int)(CScreen::m_sWidthScale * 320.0f),
                                                (int)(CScreen::m_sHeightScale * (offset + 1.0)));
        break;
    }
    }
    switch (property) {
    case 1: property = 4; break;
    case 2: property = 5; break;
    case 3: property = 6; break;
    case 7: property = 8; break;
    }
    popups[placement][slot].Set_property(property);
    popups[placement][slot].Set_onScreenTime(time);
    popups[placement][slot].Set_textSize(size);
    popups[placement][slot].ChangeAvailability(0);
}
