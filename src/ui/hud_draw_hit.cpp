// AI-assisted reconstruction from GR8E69. See docs/research/hud-drawing.md.
#if defined(DECOMP_COMPARE)
#include "HudDrawing.h"
#include <string.h>

extern _spritepolyvert HitSpriteVerts[4][3];

void CHeadsUpDisplay::DrawHitStatus() {
    float limit = 1.0f;
    for (int i = 0; i < 4; ++i) {
        if (!(hitStatus[i] <= 0.0f)) {
            memcpy(TempVerts, HitSpriteVerts[i], sizeof(HitSpriteVerts[i]));
            float opacity = hitStatus[i];
            if (!(opacity <= limit))
                opacity = limit;
            int alpha = (int)(unknown7d0 * unknown7c8 * opacity * 255.0f);
            for (int j = 0; j < 3; ++j) {
                _spritepolyvert &v = TempVerts[j];
                v.color.a = alpha;
                if (g_bInMultiplayerMode) {
                    float x, y;
                    GetCompassPosition(x, y, compassScale);
                    v.x = (v.x - 72.0f) * compassScale + x;
                    v.y = (v.y - 384.0f) * compassScale + y;
                } else {
                    v.x *= CScreen::m_sWidthScale;
                    v.y *= CScreen::m_sHeightScale;
                }
            }
            if (g_bInMultiplayerMode)
                hitMeterSprite->field1c = hitMeterSprite->field20 = 0;
            hitMeterSprite->DrawPoly(TempVerts, 3, (CSprite::EPolyPrimType)3);
        }
    }
}
#endif
