// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "Objectives.h"

extern int g_bCoopMultiplayer, g_bInMultiplayerMode;
extern PopUpMessage g_popUpMessage;
extern int g_prompt, g_promptstart, g_promptColumn, g_promptLineWidth, g_promptMaxSize;
extern char *g_promptCursor;
extern char g_promptBuffer[20][80];

static inline void SetNewest(PopUpMessageHandler *handler, short viewport, short message) {
    handler->slots658[viewport] = message;
}

void SetUpMessage(short viewport) {
    static short yPUMID = 0;
    if (yPUMID == 255)
        yPUMID = 0;
    else
        ++yPUMID;
    if (!g_bCoopMultiplayer && !g_bInMultiplayerMode)
        viewport = 0;
    g_popUpMessage.Set_viewportID(viewport);
    g_popUpMessage.Set_messageID(yPUMID);
    SetNewest(g_pPopUpMessageHandler, viewport, yPUMID);
}

void QueuePromptBuffer() {
    g_prompt = (g_prompt + 1) % 20;
    g_promptCursor = g_promptBuffer[g_prompt];
    g_promptColumn = 0;
}
