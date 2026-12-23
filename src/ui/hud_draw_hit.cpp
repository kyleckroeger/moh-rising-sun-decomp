// AI-assisted reconstruction from GR8E69. See docs/research/hud-drawing.md.
#if defined(DECOMP_COMPARE)
#include "HudDrawing.h"
#include <string.h>

extern _spritepolyvert HitSpriteVerts[4][3];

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
                if (g_bInMultiplayerMode) {
                    float x, y;
                    GetCompassPosition(x, y, compassScale);
                    TempVerts[j].x = (TempVerts[j].x - 72.0f) * compassScale + x;
                    TempVerts[j].y = (TempVerts[j].y - 384.0f) * compassScale + y;
                } else {
                    TempVerts[j].x *= CScreen::m_sWidthScale;
                    TempVerts[j].y *= CScreen::m_sHeightScale;
                }
            }
            if (g_bInMultiplayerMode)
                hitMeterSprite->field20 = hitMeterSprite->field1c = 0;
            hitMeterSprite->DrawPoly(TempVerts, 3, (CSprite::EPolyPrimType)3);
        }
    }
}
#endif
