#ifndef GAME_FONT_LIBRARY_H
#define GAME_FONT_LIBRARY_H
// The FONT library's record, a scoped view, and its text entry points. Member names follow what the code does with them.

struct FONT {
    unsigned char unknown00[10];
    unsigned short count;
    unsigned int flags;
    unsigned char unknown10[2];
    unsigned char descent;
    unsigned char ascent;
    int table;
    unsigned char unknown18[4];
    int shapeOffset;
    unsigned int color;
    unsigned char unknown24[4];
    float depth;
    unsigned char unknown2c[12];
    float scaleX;
    float scaleY;
    unsigned char unknown40[8];
    int field48;
    int field4c;
};

// The FONT library's text entry points; floats pass in registers.
extern "C" void FONT_getrecta(FONT *font, const unsigned char *text, float *x, float *y, float *w, float *h);
extern "C" void FONT_drawtexta(FONT *font, float x, float y, const unsigned char *text);
extern "C" void FONT_getrectw(FONT *font, const unsigned short *text, float *x, float *y, float *w, float *h);
extern "C" void FONT_drawtextw(FONT *font, float x, float y, const unsigned short *text);
#endif
