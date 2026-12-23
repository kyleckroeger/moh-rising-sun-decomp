// AI-assisted GR8E69 reconstruction; see docs/research/feng-lifecycle.md.
#include "FELocalizer.h"
#include <string.h>
int CompareUpper(const short *, const char *);
int CompareUpperSubst(const short *, const char *);
int WideToCharString(char *, const short *);
int AtoI(const char *);
// Inferred helper.
static inline FENode *Head(const FEMinList &l) { return (FENode *)l.head; }
int FELocalizer::ReadLocaleData(void *buffer, unsigned long size) {
    short wide[2048]; char text[2048], label[256];
    unsigned long offset = 0;
    int index = 0;
    FEWideString value;
    char *data = (char *)buffer;
    if (!ReadNextString(wide, data, offset, size)) return 0;
    if (CompareUpper(wide, "[HEADER]")) return 0;
    int read;
    do {
        read = ReadNextString(wide, data, offset, size);
    } while (read && CompareUpperSubst(wide, "Languages"));
    if (!read) return 0;
    unsigned long i = 9;
    WideToCharString(text, wide);
    while (text[i] && (unsigned long)(text[i] - '0') > 9) ++i;
    SetNumLanguages(AtoI(text + i));
    for (i = 0; i < numLanguages; ++i)
        if (ReadNextString(wide, data, offset, size) && WideToCharString(text, wide)) SetLanguageName(text, i);
    int more;
    do {
        wide[0] = 0;
        more = ReadNextString(wide, data, offset, size);
        if (!wide[0]) continue;
        if (!CompareUpperSubst(wide, "[LABEL]")) {
            WideToEscapeString(label, wide + 8);
            value = (const char *)0;
            SetString(label, 0, value);
            index = GetLabelIndex(label);
        } else if (!CompareUpperSubst(wide, "[PLATFORM]")) {
            WideToEscapeString(text, wide + 11); entries[index].SetPlatform(text);
        } else if (!CompareUpperSubst(wide, "[COMMENT]")) {
            WideToEscapeString(text, wide + 10); entries[index].SetComment(text);
        } else if (!CompareUpperSubst(wide, "[FLAGS]")) {
            WideToEscapeString(text, wide + 8); entries[index].SetFlags(text);
        } else if (!CompareUpperSubst(wide, "[MAX_SIZE]")) {
            WideToEscapeString(text, wide + 11); entries[index].SetSize(text);
        } else {
            FENode *node = Head(languages);
            unsigned long language = 0;
            while (node && CompareUpperSubst(wide + 1, node->name)) {
                node = (FENode *)node->next;
                ++language;
            }
            if (node) {
                value = wide + strlen(node->name) + 3;
                entries[index].strings[language] = value;
            }
        }
    } while (more);
    return 1;
}
