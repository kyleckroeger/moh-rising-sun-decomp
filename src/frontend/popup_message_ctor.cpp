// Codex-assisted adaptation from Frontline src/game/popup.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#if defined(DECOMP_COMPARE)
#include "PopUpMessage.h"
#include "PopupScale.h"
#include <string.h>

extern int g_bCoopMultiplayer;
extern int g_bInMultiplayerMode;

static const float coopTime[] __attribute__((section(".rodata.coop_time"), aligned(4))) = {3.5f};

PopUpMessage::PopUpMessage() {
    if (g_bCoopMultiplayer)
        onScreenTime = coopTime[0];
    else if (g_bInMultiplayerMode)
        onScreenTime = 1.0f;
    else
        onScreenTime = 5.0f;
    screenLocX = (unsigned short)(320.0f * CScreen::m_sWidthScale);
    int margin = 2;
    screenLocY = ScalePopupY(margin + 1.0);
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
#endif
