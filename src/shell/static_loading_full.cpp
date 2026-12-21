// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "LoadingScreenDrawing.h"

void CStaticScreen::DrawLoadingScreenFull(CSprite &sprite) {
    screen->GetOrthographicDrawContext()->Begin(1);
    float width = CScreen::m_sWidth;
    float height = CScreen::m_sHeight;
    _spritepolyvert quad[4] = {{0, 0, 0, 0, 1.0f, {128, 128, 128, 255}},
                               {1.0f, 0, width, 0, 1.0f, {128, 128, 128, 255}},
                               {1.0f, 1.0f, width, height, 1.0f, {128, 128, 128, 255}},
                               {0, 1.0f, 0, height, 1.0f, {128, 128, 128, 255}}};
    _spritepolyvert *vertices = quad;
    sprite.DrawPoly(vertices, 4, CSprite::Polygon);
    if (progressBar) {

        _spritepolyvert bar[4] = {{0, 0, 0, CScreen::m_sHeightScale * 361.0f, 1.0f, {128, 128, 128, 255}},
                                  {1.0f,
                                   0,
                                   CScreen::m_sWidthScale * 640.0f,
                                   CScreen::m_sHeightScale * 361.0f,
                                   1.0f,
                                   {128, 128, 128, 255}},
                                  {1.0f,
                                   1.0f,
                                   CScreen::m_sWidthScale * 640.0f,
                                   CScreen::m_sHeightScale * 361.0f + CScreen::m_sHeightScale * 5.0f,
                                   1.0f,
                                   {128, 128, 128, 255}},
                                  {0,
                                   1.0f,
                                   0,
                                   CScreen::m_sHeightScale * 361.0f + CScreen::m_sHeightScale * 5.0f,
                                   1.0f,
                                   {128, 128, 128, 255}}};
        progressBar->DrawPoly(bar, 4, CSprite::Polygon);
    }
    if (icon) {
        float center = CScreen::m_sVideoMode == 0 ? 80.0f : 40.0f;

        _spritepolyvert left[4] = {{0,
                                    0,
                                    center * CScreen::m_sWidthScale - CScreen::m_sWidthScale * 16.0f,
                                    CScreen::m_sHeightScale * 60.0f - CScreen::m_sHeightScale * 16.0f,
                                    1.0f,
                                    {128, 128, 128, 255}},
                                   {1.0f,
                                    0,
                                    center * CScreen::m_sWidthScale + CScreen::m_sWidthScale * 16.0f,
                                    CScreen::m_sHeightScale * 60.0f - CScreen::m_sHeightScale * 16.0f,
                                    1.0f,
                                    {128, 128, 128, 255}},
                                   {1.0f,
                                    1.0f,
                                    center * CScreen::m_sWidthScale + CScreen::m_sWidthScale * 16.0f,
                                    CScreen::m_sHeightScale * 60.0f + CScreen::m_sHeightScale * 16.0f,
                                    1.0f,
                                    {128, 128, 128, 255}},
                                   {0,
                                    1.0f,
                                    center * CScreen::m_sWidthScale - CScreen::m_sWidthScale * 16.0f,
                                    CScreen::m_sHeightScale * 60.0f + CScreen::m_sHeightScale * 16.0f,
                                    1.0f,
                                    {128, 128, 128, 255}}};

        _spritepolyvert right[4] = {
            {0,
             0,
             (640.0f - center) * CScreen::m_sWidthScale - CScreen::m_sWidthScale * 16.0f,
             CScreen::m_sHeightScale * 60.0f - CScreen::m_sHeightScale * 16.0f,
             1.0f,
             {128, 128, 128, 255}},
            {1.0f,
             0,
             (640.0f - center) * CScreen::m_sWidthScale + CScreen::m_sWidthScale * 16.0f,
             CScreen::m_sHeightScale * 60.0f - CScreen::m_sHeightScale * 16.0f,
             1.0f,
             {128, 128, 128, 255}},
            {1.0f,
             1.0f,
             (640.0f - center) * CScreen::m_sWidthScale + CScreen::m_sWidthScale * 16.0f,
             CScreen::m_sHeightScale * 60.0f + CScreen::m_sHeightScale * 16.0f,
             1.0f,
             {128, 128, 128, 255}},
            {0,
             1.0f,
             (640.0f - center) * CScreen::m_sWidthScale - CScreen::m_sWidthScale * 16.0f,
             CScreen::m_sHeightScale * 60.0f + CScreen::m_sHeightScale * 16.0f,
             1.0f,
             {128, 128, 128, 255}}};
        icon->DrawPoly(left, 4, CSprite::Polygon);
        icon->DrawPoly(right, 4, CSprite::Polygon);
    }
    screen->GetOrthographicDrawContext()->End();
    WaitScreen();
}
