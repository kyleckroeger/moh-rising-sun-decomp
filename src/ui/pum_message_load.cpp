// AI-assisted reconstruction from GR8E69 pumhandler.cpp. See docs/Objectives.md.
#include "Objectives.h"
#include "StringCRC.h"
#include <string.h>

extern "C" void *DWI_alloc(const char *, int, int);
void *TLT_LoadFileFromSystemBigFile(const char *, int *);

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
