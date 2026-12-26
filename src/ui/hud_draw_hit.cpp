// AI-assisted reconstruction from GR8E69. See docs/research/hud-drawing.md.
#include "HudDrawing.h"
#include <string.h>

extern _spritepolyvert HitSpriteVerts[4][3];

void CHeadsUpDisplay::DrawHitStatus() {
    // This discarded comparison makes ProDG set up the flag address before
    // the loop index. The first load still occurs at the first active vertex.
    const bool nonBooleanMode = g_bInMultiplayerMode != static_cast<bool>(g_bInMultiplayerMode);
    (void)nonBooleanMode;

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
                    const float widthScale = CScreen::m_sWidthScale;
                    const float heightScale = CScreen::m_sHeightScale;
                    TempVerts[j].x *= widthScale;
                    TempVerts[j].y *= heightScale;
                }
            }
            if (g_bInMultiplayerMode)
                hitMeterSprite->scaleHorizontal = hitMeterSprite->scaleVertical = 0;
            hitMeterSprite->DrawPoly(TempVerts, 3, CSprite::Triangles);
        }
    }
}
