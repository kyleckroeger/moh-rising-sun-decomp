// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#ifndef GAME_FONT_DRIVER_H
#define GAME_FONT_DRIVER_H
#include "FontLibrary.h"

/* inferred: a glyph record (12 bytes, or 16 with the wide-advance flag):
   code, size, advance and offsets */
struct FONTCHAR {
    unsigned short code;
    unsigned char width;
    unsigned char height;
    unsigned short textureX, textureY;
    signed char advance;
    signed char xoffset;
    signed char yoffset;
    unsigned char unknown0b[3];
    short wideAdvance;
};

/* inferred: one queued glyph of a batched draw */
struct FONTCHARBUF {
    FONTCHAR* glyph;
    float x;
    float y;
};

/* inferred: the current driver's glyph draw and begin/end hooks, and the
   extended driver's batched draws (with and without user data) */
struct FONTDRIVER {
    void (*draw)(FONT*, const FONTCHAR*, float, float);
    void (*begin)(FONT*);
    void (*end)(FONT*);
    void (*create)(void*);
    void (*destroy)(void*);
};

struct FONTDRIVEREXT {
    int size;
    void (*drawbatch)(FONT*, FONTCHARBUF*, int);
    void* unknown08;
    void (*drawbatchuser)(FONT*, FONTCHARBUF*, int, void*, int);
    unsigned char unknown10[12];
};

extern FONTDRIVER* FONTcurrentdriver;
extern FONTDRIVEREXT FONTcurrentdriverext;

#endif
