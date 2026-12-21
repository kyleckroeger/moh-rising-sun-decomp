// AI-assisted GR8E69 reconstruction. See docs/research/hud-drawing.md.
#if defined(DECOMP_COMPARE)
#include "HudDrawing.h"
#include <string.h>

extern _spritepolyvert standardCenteredVerts[4], standardTopLeftVerts[4];
void MathFunRotateAboutY(float *, float *, float);

void CHeadsUpDisplay::DrawSprite(float x, float y, float width, float height,
                                 CSprite &sprite, CColor color, bool centered, float angle) {
    if (centered)
        memcpy(TempVerts, standardCenteredVerts, sizeof(standardCenteredVerts));
    else
        memcpy(TempVerts, standardTopLeftVerts, sizeof(standardTopLeftVerts));

    for (int i = 0; i < 4; ++i) {
        TempVerts[i].color.r = color.r;
        TempVerts[i].color.g = color.g;
        TempVerts[i].color.b = color.b;
        TempVerts[i].color.a = color.a;
    }

    if (!centered) {
        TempVerts[2].x = width;
        TempVerts[1].x = width;
        TempVerts[3].y = height;
        TempVerts[2].y = height;
    } else {
        for (int i = 0; i < 4; ++i) {
            TempVerts[i].x *= width;
            TempVerts[i].y *= height;
        }
    }

    if (angle != 0.0f) {
        for (int i = 0; i < 4; ++i)
            MathFunRotateAboutY(&TempVerts[i].x, &TempVerts[i].y, angle);
    }

    for (int i = 0; i < 4; ++i) {
        TempVerts[i].x += x;
        TempVerts[i].y += y;
    }
    sprite.DrawPoly(TempVerts, 4, (CSprite::EPolyPrimType)5);
}
#endif
