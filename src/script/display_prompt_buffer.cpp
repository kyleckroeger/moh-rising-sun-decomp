// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "Objectives.h"
#include "Screen.h"

extern int g_bCoopMultiplayer, g_bInMultiplayerMode;
extern PopUpMessage g_popUpMessage;
extern int g_prompt, g_promptstart, g_promptColumn;
extern char *g_promptCursor;
extern char g_promptBuffer[20][80];

void PromptUserMessage(char *, PopUpMessageHandler *, PopUpMessage *);
void SetUpMessage(short);

// Inferred inline helper. The row is taken by reference; the original keeps its value in a register.
static inline unsigned short LineY(const int &line) {
    return (line + 1.0) * CScreen::m_sHeightScale;
}

void displayPromptBuffer(short viewport, float duration) {
    int i = g_prompt;
    while (i != g_promptstart) {
        int line = 2;
        g_popUpMessage.Set_placement(4);
        const int &coop = g_bCoopMultiplayer;
        g_popUpMessage.Set_screenLocs((unsigned short)(320.0f * CScreen::m_sWidthScale),
                                     LineY(line));
        g_popUpMessage.Set_property(1);
        float seconds;
        if (!(duration >= 0.0f)) {
            if (coop)
                seconds = 3.5f;
            else if (g_bInMultiplayerMode)
                seconds = 1.0f;
            else
                seconds = 5.0f;
        } else
            seconds = duration;
        g_popUpMessage.Set_onScreenTime(seconds);
        g_popUpMessage.Set_textSize(22);
        g_popUpMessage.Set_rgba(63, 63, 63, 128);
        g_popUpMessage.SetString(g_promptBuffer[i]);
        SetUpMessage(viewport);
        PromptUserMessage(g_promptBuffer[i], g_pPopUpMessageHandler, &g_popUpMessage);
        i = i ? i - 1 : 19;
    }
    g_promptstart = g_prompt;
    g_prompt = (g_prompt + 1) % 20;
    g_promptCursor = g_promptBuffer[g_prompt];
    g_promptColumn = 0;
}
