// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "Objectives.h"
#include <string.h>

extern int g_promptColumn, g_promptLineWidth, g_promptMaxSize;
extern char *g_promptCursor;

void QueuePromptBuffer();

void appendMessageToPrompt(const char *text, int) {
    int length = strlen(text);
    int maxSize = g_promptMaxSize;
    int width = g_promptLineWidth;
    while (length > maxSize - g_promptColumn) {
        const char *cursor = text;
        while (cursor - text <= width - g_promptColumn) {
            const char *space = strchr(cursor, ' ');
            if (space) {
                if (space + 1 - text > maxSize - g_promptColumn)
                    break;
                cursor = space + 1;
            } else {
                break;
            }
        }
        int bytes = cursor - text;
        strncpy(g_promptCursor, text, bytes);
        g_promptCursor[bytes] = 0;
        text = cursor;
        QueuePromptBuffer();
        length = strlen(text);
    }
    strcpy(g_promptCursor, text);
    g_promptCursor += length;
    g_promptColumn += length;
}
