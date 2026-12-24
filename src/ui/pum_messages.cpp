// AI-assisted GR8E69 reconstruction from pumhandler.cpp.
// See docs/research/frontend-popup-display.md and docs/Objectives.md.
#include "Objectives.h"
#include "StringCRC.h"
#include <string.h>

#include "GameSettings.h"
#include "SubtitleAllocation.h"
#include <stdio.h>

extern "C" int isdigit(int);
extern int MAX_SUBTITLE_LINES;
extern int g_NumPlayers;
extern char strError[256] asm("strError.8180");

static inline void InsertSubtitle(dwi::list<QueuedSubtitle> &queue,
                                  dwi::list_node<QueuedSubtitle> *position,
                                  const QueuedSubtitle &line) {
    queue.insert(position, line);
}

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
    bool full = false;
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
        const char *end;
        if (next && next - text < 40) {
            end = next;
            // Check the span before looking one character back, even for an empty line.
            goto CheckSpace;
            do {
                --end;
            CheckSpace:
                if (end <= text) break;
            } while (end[-1] == ' ');

            // The numeric loop tests a flag that the original never sets.
            bool done = false;
            const char *marker;
            goto CheckMarker;
            do {
                switch (*next++) {
                case ' ':
                    break;
                case '\\':
                    if (*next == 'n') ++next;
                    break;
                case '[': {
                    float scale = 1.0f;
                    int fraction = 0;
                    float seconds = 0.0f;
                    do {
                        if (isdigit(*next)) {
                            int digit = *next - '0';
                            if (fraction) {
                                scale *= 0.1;
                                seconds += scale * digit;
                            } else seconds = seconds * 10.0f + digit;
                        } else if (*next == '.') fraction = 1;
                        else break;
                        ++next;
                    } while (!done);
                    nextDelay = seconds;
                    if (*next == ']') ++next;
                    break;
                }
                }
            CheckMarker:
                // A single pass gives ProDG the original register order for the
                // marker lookup and the numeric loop flag.
                do {
                    marker = strchr(" \\[", *next);
                } while (false);
            } while (marker);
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
            full = g_subtitle_queue.size() == 20;
            if (!full)
                InsertSubtitle(g_subtitle_queue, &g_subtitle_queue.head, line);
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

extern "C" void *DWI_alloc(const char *, int, int);
void *TLT_LoadFileFromSystemBigFile(const char *, int *);

CUserMessageTable::CUserMessageTable() {
    records = 0;
    field08 = 0;
    field04 = 0;
    crcTable = 0;
    count = 0;
}

CUserMessageTable::~CUserMessageTable() {
    Unload();
}

void CUserMessageTable::Load(char *strings, char *lengths, char *names) {
    if (Loaded())
        return;
    field04 = TLT_LoadFileFromSystemBigFile(strings, 0);
    field08 = TLT_LoadFileFromSystemBigFile(lengths, 0);
    if (!field04 || !field08) {
        Unload();
        return;
    }
    CreateUMStructFromFile();
    if (names && count > 0) {
        char *source = (char *)TLT_LoadFileFromSystemBigFile(names, 0);
        if (source) {
            crcTable = (unsigned int *)DWI_alloc("source/UserInterface/pumhandler.cpp:1374", count * 4, 1024);
            int index = 0;
            // The target assumes short, whitespace-terminated names.
            char token[128];
            char *out = token;
            memset(token, 0, 128);
            while (*source != ' ' && *source != '\t' && *source != '\n' && *source != '\r')
                *out++ = *source++;
            while (index < count && token[0]) {
                char *end = strpbrk(token, " \t\n\r");
                if (end)
                    *end = 0;
                crcTable[index++] = GetStringCRC(token);
                if (index == count)
                    break;
                while (*source == ' ' || *source == '\t' || *source == '\n' || *source == '\r')
                    ++source;
                memset(token, 0, 128);
                out = token;
                while (*source != ' ' && *source != '\t' && *source != '\n' && *source != '\r')
                    *out++ = *source++;
            }
        }
    }
}
