// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#if defined(DECOMP_COMPARE)
#include "Objectives.h"
#include "CameraShake.h"
#include "Screen.h"
#include <string.h>

extern int g_bCoopMultiplayer, g_bInMultiplayerMode;
extern PopUpMessage g_popUpMessage;
extern int g_promptLineWidth, g_promptMaxSize;

void PromptUserMessage(char *, PopUpMessageHandler *, PopUpMessage *);
void SetUpMessage(short);

extern CPlayerObject *g_pTriggeringPlayer;
extern int g_iHintBufferIndex;
extern char g_szHintBuffer[8][80];


static const float displayTimes[] __attribute__((section(".rodata.times"), aligned(4))) = {3.5f, 1.0f, 5.0f};

// The row is taken by reference; the original keeps its value in a register instead of folding it.
static inline unsigned short LineY(const int &line) {
    return (line + 1.0) * CScreen::m_sHeightScale;
}

void DisplayHintText(const char *text) {
    int count = 0;
    int length = strlen(text);
    if (g_bInMultiplayerMode)
        return;
    while (length > g_promptLineWidth) {
        const char *cursor = text;
        ++count;
        while (cursor - text <= g_promptLineWidth) {
            const char *space = strchr(cursor, ' ');
            if (space) {
                ++space;
                if (space - text > g_promptMaxSize)
                    break;
                cursor = space;
            } else {
                if (length <= g_promptMaxSize)
                    cursor = text + length;
                break;
            }
        }
        int bytes = cursor - text;
        strncpy(g_szHintBuffer[g_iHintBufferIndex], text, bytes);
        g_szHintBuffer[g_iHintBufferIndex][bytes] = 0;
        g_iHintBufferIndex = g_iHintBufferIndex == 7 ? 0 : g_iHintBufferIndex + 1;
        text = cursor;
        length = strlen(text);
    }
    if (length > 0) {
        ++count;
        strcpy(g_szHintBuffer[g_iHintBufferIndex], text);
        g_iHintBufferIndex = g_iHintBufferIndex == 7 ? 0 : g_iHintBufferIndex + 1;
    }
    if (g_pTriggeringPlayer)
        SetUpMessage(g_pTriggeringPlayer->promptSlot);
    else
        SetUpMessage(-1);
    int i = g_iHintBufferIndex ? g_iHintBufferIndex - 1 : 7;
    while (--count >= 0) {
        int line = 2;
        g_popUpMessage.Set_placement(4);
        g_popUpMessage.Set_screenLocs((unsigned short)(320.0f * CScreen::m_sWidthScale), LineY(line));
        g_popUpMessage.Set_property(1);
        float duration;
        if (g_bCoopMultiplayer)
            duration = displayTimes[0];
        else if (g_bInMultiplayerMode)
            duration = displayTimes[1];
        else
            duration = displayTimes[2];
        g_popUpMessage.Set_onScreenTime(duration);
        g_popUpMessage.Set_textSize(22);
        g_popUpMessage.Set_rgba(115, 115, 100, 255);
        g_popUpMessage.SetString(g_szHintBuffer[i]);
        PromptUserMessage(g_szHintBuffer[i], g_pPopUpMessageHandler, &g_popUpMessage);
        i = i ? i - 1 : 7;
    }
}
#endif
