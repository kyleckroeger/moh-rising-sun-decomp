// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "Font.h"

template <class T> void FONT_drawtextx(FONT*, float, float, const T*, void*);
template <class T> void FONT_getrectx(FONT*, const T*, float*, float*, float*, float*);

// The other case of an ASCII or Latin-1 letter, or zero.
static int FONT_switchcase(int ch) {
    if (ch >= 'A' && ch <= 'Z')
        return ch + 32;
    if (ch >= 'a' && ch <= 'z')
        return ch - 32;
    if (ch >= 0xc0 && ch <= 0xd6)
        return ch + 32;
    if (ch >= 0xd8 && ch <= 0xde)
        return ch + 32;
    if (ch >= 0xe0 && ch <= 0xf6)
        return ch - 32;
    if (ch >= 0xf8 && ch <= 0xfe)
        return ch - 32;
    return 0;
}

extern "C" {
void FONT_drawtexta(FONT* font, float x, float y, const unsigned char* text) {
    FONT_drawtextx<unsigned char>(font, x, y, text, 0);
}

void FONT_drawtextw(FONT* font, float x, float y, const unsigned short* text) {
    FONT_drawtextx<unsigned short>(font, x, y, text, 0);
}

void FONT_getrecta(FONT* font, const unsigned char* text, float* x, float* y, float* w, float* h) {
    FONT_getrectx<unsigned char>(font, text, x, y, w, h);
}

void FONT_getrectw(FONT* font, const unsigned short* text, float* x, float* y, float* w, float* h) {
    FONT_getrectx<unsigned short>(font, text, x, y, w, h);
}
}
