// AI-assisted reconstruction from GR8E69. See docs/research/hud-drawing.md.
#if defined(DECOMP_COMPARE)
#include "HudDrawing.h"

void CHeadsUpDisplay::DrawTargetName(float elapsed) {
    if (!(targetTime <= 0.0f)) {
        float alpha;
        if (!(targetTime >= 0.5f))
            alpha = (targetTime + targetTime) * 255.0f;
        else
            alpha = 255.0f;
        CFont *font = bulletText;
        CColor old = font->GetColor();
        font->SetColor(CColor(192, 192, 192, (int)alpha));
        float x, y, width, height, sx, sy;
        FONT_getrecta(font->handle, (const unsigned char *)targetName, &x, &y, &width, &height);
        font->GetScale(sx, sy);
        float scale = g_NumPlayers > 2 ? 0.5f : 0.75f;
        font->SetScale(scale, scale);
        float posX = (int)(g_viewport.left + g_viewport.width * 0.5f);
        float posY = (int)(g_viewport.top + g_viewport.height * 0.5f - scale * 24.0f);
        font->SetColor(CColor(192, 192, 192, (int)alpha));
        font->SetScale(scale, scale);
        int justification = font->GetJustification();
        font->SetJustification(6);
        font->DrawText(posX, posY, targetName);
        font->SetJustification(justification);
        targetTime -= elapsed * 0.0166833512f;
        font->SetScale(sx, sy);
        font->SetColor(old);
    }
}
#endif
