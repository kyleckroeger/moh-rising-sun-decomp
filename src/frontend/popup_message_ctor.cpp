// Codex-assisted adaptation from Frontline src/game/popup.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#include "PopUpMessage.h"
#include "PopupScale.h"
#include <string.h>

extern int g_bCoopMultiplayer;
extern int g_bInMultiplayerMode;

static const float coopTime[] __attribute__((section(".rodata.coop_time"), aligned(4))) = {3.5f};

PopUpMessage::PopUpMessage() {
    float time;
    if (g_bCoopMultiplayer)
        time = coopTime[0];
    else if (g_bInMultiplayerMode)
        time = 1.0f;
    else
        time = 5.0f;

    do {
        onScreenTime = time;
    } while (false);

    float width = CScreen::m_sWidthScale;
    screenLocX = (unsigned short)(320.0f * width);
    int margin = 2;
    screenLocY = ScalePopupTop(margin, CScreen::m_sHeightScale);
    top = screenLocY;
    bottom = ScalePopupY(popupBottom);
    field16 = 4;
    r = g = b = 35;
    a = 70;
    textSize = 22;
    property = 1;
    placement = 4;
    available = 1;
    messageID = viewportID = -1;
    memset(string, 0, sizeof(string));
}
