// AI-assisted GR8E69 reconstruction. See docs/research/frontend-popup-display.md.
#ifdef DECOMP_COMPARE
static const float decimalBase[] __attribute__((section(".rodata.decimal"), aligned(4))) = {10.0f};
#include "Objectives.h"
#include "GameSettings.h"
#include "SubtitleAllocation.h"
#include <stdio.h>
#include <string.h>

extern "C" int isdigit(int);
extern int MAX_SUBTITLE_LINES;
extern int g_NumPlayers;
extern char strError[256] asm("strError.8180");


int DisplaySubtitle(int id, CColor color) {
    if (id < 0) return 0;
    const char *text = g_pPopUpMessageHandler->tables[1].GetString(id);
    if (!text || *text != '^') {
        int enabled = 0;
        for (int i = 0; i < g_NumPlayers && !enabled; ++i) {
            if (g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[i]].languageSelected)
                enabled = 1;
        }
        if (!enabled) return 0;
    }

    float lines = MAX_SUBTITLE_LINES;
    float lineTime = 1.5f;
    float duration = lines * lineTime;
    if (!text) {
        memset(strError, 0, 256);
        sprintf(strError, "DisplaySubtitle: No message found for index # %d.\n", id);
        return 0;
    }
    if (*text == '^') ++text;
    const char *end = 0;
    if (!g_subtitle_queue_initialized) {
        g_subtitle_queue.reserve(20);
        g_subtitle_queue_initialized = 1;
    }

    int previous = g_subtitle_queue.count;
    float delay = 0.0f;
    const char *next = text;
    while (text && *text) {
        float nextDelay = delay;
        next = strpbrk(text, "[\\");
        if (next && next - text < 40) {
            end = next;
            while (end > text) {
                if (end[-1] == ' ') --end;
                else break;
            }
            while (strchr(" \\[", *next)) {
                switch (*next++) {
                case ' ':
                    break;
                case '\\':
                    if (*next == 'n') ++next;
                    break;
                case '[': {
                    float scale = 1.0f;
                    int fraction = 0;
                    // The original tests a flag here that nothing sets.
                    bool done = false;
                    float seconds = 0.0f;
                    while (!done) {
                        if (isdigit(*next)) {
                            int digit = *next - '0';
                            if (fraction) {
                                scale *= 0.1;
                                seconds += scale * digit;
                            } else seconds = seconds * decimalBase[0] + digit;
                        } else if (*next == '.') fraction = 1;
                        else break;
                        ++next;
                    }
                    nextDelay = seconds;
                    if (*next == ']') ++next;
                    break;
                }
                }
            }
        } else {
            int length = strlen(text);
            if (length > 40) {
                end = text + 40;
                const char *limit = end;
                while (end > text && *--end != ' ') {}
                if (end == text) end = next = limit;
                else next = end + 1;
            } else end = next = text + length;
        }
        if (end != text) {
            QueuedSubtitle line;
            int length = end - text;
            strncpy(line.text, text, length);
            line.text[length] = 0;
            line.unknown00 = delay;
            line.time = duration;
            line.color = color;
            if (g_subtitle_queue.size() != 20) g_subtitle_queue.push_back(line);
        }
        delay = nextDelay;
        text = next;
    }

    float ends[20];
    float start = 0.0f;
    int i = 0;
    for (dwi::list<QueuedSubtitle>::iterator it = g_subtitle_queue.begin();
         it != g_subtitle_queue.end(); ++it, ++i) {
        if (i < previous) {
            ends[i] = (*it).delay + (*it).time;
        } else {
            (*it).time = duration;
            if (i < MAX_SUBTITLE_LINES) (*it).delay = 0.0f;
            else (*it).delay = ends[i - MAX_SUBTITLE_LINES];
            if (i == previous) start = (*it).delay;
            if (!((*it).delay >= (*it).unknown00 + start))
                (*it).delay = (*it).unknown00 + start;
            if (i == 0) (*it).time = MAX_SUBTITLE_LINES * lineTime;
            else if (!((*it).delay <= ends[i - 1])) (*it).time = MAX_SUBTITLE_LINES * lineTime;
            else (*it).time = ends[i - 1] + lineTime - (*it).delay;
            ends[i] = (*it).delay + (*it).time;
        }
    }
    return 1;
}
#endif
