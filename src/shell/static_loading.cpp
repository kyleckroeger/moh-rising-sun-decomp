// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "LoadingScreenDrawing.h"

// Immediately follows the two aligned conversion constants.
static const float unit[] __attribute__((section(".rodata.unit"), aligned(4))) = {1.0f};

void CStaticScreen::DrawLoadingScreen(CSprite &sprite) {
    screen->GetOrthographicDrawContext()->BeginDraw(true);
    float width = CScreen::m_sWidth;
    float height = CScreen::m_sHeight;
    _spritepolyvert quad[4] = {{0, 0, 0, 0, unit[0], {128, 128, 128, 255}},
                               {unit[0], 0, width, 0, unit[0], {128, 128, 128, 255}},
                               {unit[0], unit[0], width, height, unit[0], {128, 128, 128, 255}},
                               {0, unit[0], 0, height, unit[0], {128, 128, 128, 255}}};
    _spritepolyvert *vertices = quad;
    sprite.DrawPoly(vertices, 4, CSprite::Polygon);
    screen->GetOrthographicDrawContext()->EndDraw();
    WaitScreen();
}
