// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#ifndef GAME_EAGL_FONT_H
#define GAME_EAGL_FONT_H
#include "FontDriver.h"
#include "EAGLRenderContext.h"

namespace EAGL {
class EAGLFont {
  public:
    static ViewPort *viewport;
    static GeoPrimState savestate;
    static int projection;
    static void drawarray(FONT *, FONTCHARBUF *, int);
    static void createfont(FONT *);
    static void startdraw(FONT *);
    static void draw(FONT *, const FONTCHAR *, float, float);
    static void destroyfont(FONT *);
    static void enddraw(FONT *);
    static void UnknownProfile(); // Stand-in, see fonteagl.cpp.
};

// Inferred GameCube driver views. The first word of FontDrawData is FONT::color.
struct FontStates {
    unsigned char unknown00[28];
    GXTlutObj palette;
    GXTexObj texture;
    const SHAPE *clut;
    const SHAPE *shape;
};
struct FontDrawData {
    unsigned int color;
    unsigned int unknown04;
    float depth;
    unsigned int unknown0c;
    float offsetY, offsetX;
    float scaleX, scaleY;
    float invHeight, invWidth;
    unsigned char unknown28[52];
    FontStates *states;
};

static inline FontDrawData *DrawData(FONT *font) {
    return (FontDrawData *)((char *)font + 32);
}
}
#endif
