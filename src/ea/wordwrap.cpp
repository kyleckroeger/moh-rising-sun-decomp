// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "Font.h"
#include "RcmpSubtitle.h"
#include <string.h>

template <class T> void WordWrapStringT(FONT *, float, T *, T **, bool *);

extern "C" int USTR_length(const unsigned short *);

bool TestString(FONT *font, float limit, char *text) {
    float x, y, w, h;
    FONT_getrecta(font, (const unsigned char *)text, &x, &y, &w, &h);
    return limit > w;
}

bool TestString(FONT *font, float limit, unsigned short *text) {
    float x, y, w, h;
    FONT_getrectw(font, text, &x, &y, &w, &h);
    return limit > w;
}

static unsigned int StringLength(char *text) {
    return strlen(text);
}

static unsigned int StringLength(unsigned short *text) {
    return USTR_length(text);
}

void WordWrapString(FONT *font, float limit, char *text, char **result, bool *owned) {
    WordWrapStringT(font, limit, text, result, owned);
}

void WordWrapString(FONT *font, float limit, unsigned short *text, unsigned short **result, bool *owned) {
    WordWrapStringT(font, limit, text, result, owned);
}
