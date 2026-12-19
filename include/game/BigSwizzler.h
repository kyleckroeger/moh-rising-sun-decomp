// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#ifndef GAME_BIG_SWIZZLER_H
#define GAME_BIG_SWIZZLER_H
#include <dolphin/gx/GXTexture.h>

struct SwizzlePair {
    unsigned char x, y;
};
struct SwizzleMap {
    unsigned int width, height;
    SwizzlePair *pixels;
    GXTexObj texture;
};
struct tBigSwizzler {
    unsigned int tileWidth, tileHeight;
    SwizzleMap tiles;
    SwizzleMap offsets;
};
struct tBigYUVSwizzler;

tBigSwizzler *NEW_tBigSwizzlerTexture(GXTexObj *);
void DELETE_tBigSwizzler(tBigSwizzler *);
void DELETE_tBigYUVSwizzler(tBigYUVSwizzler *);
tBigYUVSwizzler *NEW_tBigYUVSwizzlerTexture(GXTexObj *, GXTexObj *, GXTexObj *);
void tBigYUVSwizzler_DrawSetup(tBigYUVSwizzler *, GXTexObj *, GXTexObj *, GXTexObj *);
#endif
