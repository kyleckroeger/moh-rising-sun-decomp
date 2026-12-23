#include "Objectives.h"
#include "CameraShake.h"
#include "Screen.h"
#include "ScriptBuiltins.h"
#include <string.h>
#include "CVector3.h"
#include <stdio.h>
#include "SceneNode.h"

// AI-assisted reconstruction from GR8E69. See docs/Script.md.

extern int g_bCoopMultiplayer, g_bInMultiplayerMode;
extern PopUpMessage g_popUpMessage;
extern int g_promptLineWidth, g_promptMaxSize;

void PromptUserMessage(char *, PopUpMessageHandler *, PopUpMessage *);
void SetUpMessage(short);

extern CPlayerObject *g_pTriggeringPlayer;
extern int g_iHintBufferIndex;
extern char g_szHintBuffer[8][80];

// Inferred inline helper. The row is taken by reference; the original keeps its value in a register instead of folding it.
static inline double LineY(const int &line) {
    return (line + 1.0) * CScreen::m_sHeightScale;
}

void DisplayHintText(const char *text) {
    int count = 0;
    int length = strlen(text);
    if (g_bInMultiplayerMode)
        return;
    while (length > g_promptLineWidth) {
        const char *cursor = text;
        while (true) {
            if (cursor - text > g_promptLineWidth)
                break;
            const char *space = strchr(cursor, ' ');
            if (space) {
                if (space + 1 - text > g_promptMaxSize)
                    break;
                cursor = space + 1;
            } else {
                if (length > g_promptMaxSize)
                    break;
                cursor = text + length;
                break;
            }
        }
        int bytes = cursor - text;
        strncpy(g_szHintBuffer[g_iHintBufferIndex], text, bytes);
        g_szHintBuffer[g_iHintBufferIndex][bytes] = 0;
        g_iHintBufferIndex = g_iHintBufferIndex == 7 ? 0 : g_iHintBufferIndex + 1;
        ++count;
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
        const int &coop = g_bCoopMultiplayer;
        g_popUpMessage.Set_screenLocs((unsigned short)(320.0f * CScreen::m_sWidthScale), (unsigned short)LineY(line));
        g_popUpMessage.Set_property(1);
        float duration;
        if (coop)
            duration = 3.5f;
        else if (g_bInMultiplayerMode)
            duration = 1.0f;
        else
            duration = 5.0f;
        g_popUpMessage.Set_onScreenTime(duration);
        g_popUpMessage.Set_textSize(22);
        g_popUpMessage.Set_rgba(115, 115, 100, 255);
        g_popUpMessage.SetString(g_szHintBuffer[i]);
        PromptUserMessage(g_szHintBuffer[i], g_pPopUpMessageHandler, &g_popUpMessage);
        i = i ? i - 1 : 7;
    }
}

extern int g_prompt;
extern char g_promptBuffer[20][80];
void ReplacePromptIfNecessary(int, int &);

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
                while (true) {
                    if (cursor - text > g_promptLineWidth)
                        break;
                    const char *space = strchr(cursor, ' ');
                    if (space) {
                        if (space + 1 - text > g_promptMaxSize)
                            break;
                        cursor = space + 1;
                    } else {
                        if (length > g_promptMaxSize)
                            break;
                        cursor = text + length;
                        break;
                    }
                }
                int bytes = cursor - text;
                strncpy(g_promptBuffer[slot], text, bytes);
                g_promptBuffer[slot][bytes] = 0;
                slot = slot == 19 ? 0 : slot + 1;
                ++count;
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
            for (int left = count - 1; left >= 0; --left) {
                int line = 2;
                g_popUpMessage.Set_placement(4);
                const int &coop = g_bCoopMultiplayer;
                g_popUpMessage.Set_screenLocs((unsigned short)(320.0f * CScreen::m_sWidthScale), (unsigned short)LineY(line));
                g_popUpMessage.Set_property(1);
                float duration;
                if (coop)
                    duration = 3.5f;
                else if (g_bInMultiplayerMode)
                    duration = 1.0f;
                else
                    duration = 5.0f;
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

// AI-assisted reconstruction from GR8E69; see docs/Script.md.

extern CPlayerObject *g_pTriggeringPlayer;
extern int g_prompt;
extern char *g_promptCursor;
extern char g_promptBuffer[20][80];

void BIFunc_DisplayPromptText(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int message = *(*stack - (count - 1));
    int show = *(*stack - (count - 2));
    const char *text = g_pPopUpMessageHandler->tables[0].GetString(message);
    if (text) {
        int slot = -1;
        if (object) {
            CVector3 position;
            ((ISceneNode *)object)->GetPosition(position);
            slot = g_scene.FindClosestPlayer(position)->promptSlot;
        } else if (g_pTriggeringPlayer)
            slot = g_pTriggeringPlayer->promptSlot;
        appendMessageToPrompt(text, slot);
        if (show && g_promptCursor != g_promptBuffer[g_prompt])
            displayPromptBuffer(slot, -1.0f);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DisplayPromptInteger(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int value = *(*stack - (count - 1));
    int show = *(*stack - (count - 2));
    char text[32];
    int slot = -1;
    sprintf(text, "%d", value);
    if (object) {
        CVector3 position;
        ((ISceneNode *)object)->GetPosition(position);
        slot = g_scene.FindClosestPlayer(position)->promptSlot;
    } else if (g_pTriggeringPlayer)
        slot = g_pTriggeringPlayer->promptSlot;
    appendMessageToPrompt(text, slot);
    if (show && g_promptCursor != g_promptBuffer[g_prompt])
        displayPromptBuffer(slot, -1.0f);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
