// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#if defined(DECOMP_COMPARE)
#include "Objectives.h"
#include "CameraShake.h"
#include "Screen.h"
#include <string.h>

extern int g_bCoopMultiplayer, g_bInMultiplayerMode;
extern PopUpMessage g_popUpMessage;
extern int g_prompt, g_promptLineWidth, g_promptMaxSize;
extern char g_promptBuffer[20][80];

void PromptUserMessage(char *, PopUpMessageHandler *, PopUpMessage *);
void SetUpMessage(short);

#include "ScriptBuiltins.h"
extern CPlayerObject *g_pTriggeringPlayer;
void ReplacePromptIfNecessary(int, int &);

static const float horizontal[] __attribute__((section(".rodata.x"), aligned(4))) = {320.0f};

static const float displayTimes[] __attribute__((section(".rodata.times"), aligned(4))) = {3.5f, 1.0f, 5.0f};

// The row is taken by reference; the original keeps its value in a register instead of folding it.
static inline unsigned short LineY(const int &line) {
    return (line + 1.0) * CScreen::m_sHeightScale;
}

void BIFunc_DisplayPrompt(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int message = args[1];
    ReplacePromptIfNecessary(message, message);
    if (message > 0) {
        const char *text = g_pPopUpMessageHandler->tables[0].GetString(message);
        if (text) {
            int count = 0;
            int length = strlen(text);
            int slot = g_prompt;
            while (length > g_promptLineWidth) {
                const char *cursor = text;
                ++count;
                while (cursor - text <= g_promptLineWidth) {
                    const char *space = strchr(cursor, ' ');
                    if (space) {
                        if (space + 1 - text > g_promptMaxSize)
                            break;
                        cursor = space + 1;
                    } else {
                        if (length <= g_promptMaxSize)
                            cursor = text + length;
                        break;
                    }
                }
                int bytes = cursor - text;
                strncpy(g_promptBuffer[slot], text, bytes);
                g_promptBuffer[slot][bytes] = 0;
                slot = slot == 19 ? 0 : slot + 1;
                text = cursor;
                length = strlen(text);
            }
            if (length > 0) {
                ++count;
                strcpy(g_promptBuffer[slot], text);
                g_promptBuffer[slot][length] = 0;
                slot = slot == 19 ? 0 : slot + 1;
            }
            if (g_pTriggeringPlayer)
                SetUpMessage(g_pTriggeringPlayer->promptSlot);
            else
                SetUpMessage(-1);
            int i = slot ? slot - 1 : 19;
            while (--count >= 0) {
                int line = 2;
                g_popUpMessage.Set_placement(4);
                g_popUpMessage.Set_screenLocs((unsigned short)(horizontal[0] * CScreen::m_sWidthScale), LineY(line));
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
                g_popUpMessage.Set_rgba(63, 63, 63, 128);
                g_popUpMessage.SetString(g_promptBuffer[i]);
                PromptUserMessage(g_promptBuffer[i], g_pPopUpMessageHandler, &g_popUpMessage);
                i = i ? i - 1 : 19;
            }
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
#endif
