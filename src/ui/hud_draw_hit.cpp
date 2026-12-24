// AI-assisted reconstruction from GR8E69. See docs/research/hud-drawing.md.
#if defined(DECOMP_COMPARE)
#include "HudDrawing.h"
#include <string.h>

extern _spritepolyvert HitSpriteVerts[4][3];

static inline int InMultiplayerMode() {
    // Each active triangle reads the flag at all three vertices and again before submission.
    const volatile int &mode = g_bInMultiplayerMode;
    return mode;
}

void CHeadsUpDisplay::DrawHitStatus() {
    const float limit = 1.0f;
    for (int i = 0; i < 4; ++i) {
        if (!(hitStatus[i] <= 0.0f)) {
            memcpy(TempVerts, HitSpriteVerts[i], sizeof(HitSpriteVerts[i]));
            float fade = unknown7d0 * unknown7c8;
            float opacity = hitStatus[i];
            if (!(opacity <= limit))
                opacity = limit;
            for (int j = 0; j < 3; ++j) {
                TempVerts[j].color.a = (int)(fade * opacity * 255.0f);
                if (InMultiplayerMode()) {
                    float x, y;
                    GetCompassPosition(x, y, compassScale);
                    TempVerts[j].x = (TempVerts[j].x - 72.0f) * compassScale + x;
                    TempVerts[j].y = (TempVerts[j].y - 384.0f) * compassScale + y;
                } else {
                    const float widthScale = CScreen::m_sWidthScale;
                    const float heightScale = CScreen::m_sHeightScale;
                    TempVerts[j].x *= widthScale;
                    TempVerts[j].y *= heightScale;
                }
            }
            if (InMultiplayerMode())
                hitMeterSprite->field20 = hitMeterSprite->field1c = 0;
            hitMeterSprite->DrawPoly(TempVerts, 3, (CSprite::EPolyPrimType)3);
        }
    }
}
#endif
