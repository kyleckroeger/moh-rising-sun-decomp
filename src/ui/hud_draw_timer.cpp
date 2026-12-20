// AI-assisted reconstruction from GR8E69. See docs/research/hud-drawing.md.
#include "HudDrawing.h"

static const char timerFormat[] __attribute__((section(".rodata.timer_text"), aligned(4))) = { '%', '0', '2', 'd', ':', '%', '0', '2', 'd', 0 };
static const char timerMeasure[] __attribute__((section(".rodata.timer_text"), aligned(4))) = { '8', '8', '.', '8', '8', 0 };
static const float timerMargin[] __attribute__((section(".rodata.timer_margin"), aligned(4))) = {4.0f};

void CHeadsUpDisplay::DrawTimeRemaining() {
    float x, y, width, height, sx, sy;
    char text[80];
    int minutes = (int)floorf(minutesRemaining);
    int seconds = (int)((minutesRemaining - minutes) * 60.0f);
    if (g_bInMultiplayerMode && !(minutesRemaining <= 0.0f)) {
        sprintf(text, timerFormat, minutes, seconds);
        CColor old = bulletText->GetColor();
        bulletText->GetScale(sx, sy);
        bulletText->SetColor(CColor(160, 160, 160, 255));
        bulletText->SetScale(timerScale, timerScale);
        bulletText->GetRenderedSize(timerMeasure, width, height);
        GetCompassPosition(x, y, compassScale);
        float wide = 96.0f;
        x += (wide * compassScale) * 0.5f;
        y = g_viewport.bottom;
        if (y == CScreen::m_sHeight)
            y = floorf(y * CScreen::m_2dYScale + CScreen::m_2dYDisp + 0.5f);
        y = y - height - timerMargin[0];
        bulletText->DrawText(x, y, text);
        bulletText->SetScale(sx, sy);
        bulletText->SetColor(old);
    }
}
