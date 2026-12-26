// StaticScreen.cpp's progress bar, text and teardown: its second part. See StaticScreen.cpp for why the file is in parts.
#include "profile.h"
#include <map>
#include "Screen.h"
#include "LoadingScreenDrawing.h"
#include <math.h>
#include "DrawContext.h"
#include "Font.h"
#include "Objectives.h"
#include "Toilet.h"
#include "DwiNew.h"

void CStaticScreen::DrawLoadingProgress(float progress, char *) {
    CDrawContext *context = screen->GetOrthographicDrawContext();
    context->BeginDraw(true);
    if (progressBar) {
        _spritepolyvert bar[4] = {{0, 0, 0, CScreen::m_sHeightScale * 361.0f, 1.0f, {128, 128, 128, 255}},
                                  {progress,
                                   0,
                                   progress * 640.0f * CScreen::m_sWidthScale,
                                   CScreen::m_sHeightScale * 361.0f,
                                   1.0f,
                                   {128, 128, 128, 255}},
                                  {progress,
                                   1.0f,
                                   progress * 640.0f * CScreen::m_sWidthScale,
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
        float time = frame++;
        if (frame > 32) {
            frame = 0;
        }
        float theta = time * (6.283185307179586 / 33.0);
        float widthScale = CScreen::m_sWidthScale;
        const float &heightScale = CScreen::m_sHeightScale;
        float halfWidth = widthScale * (cosf(theta) * 16.0f);
        // The original calls sinf but leaves the vertical radius constant.
        sinf(theta);
        float halfHeight = heightScale * 16.0f;
        float center = CScreen::m_sVideoMode == 0 ? 80.0f : 40.0f;
        COORD4 leftBase[4] = {
            {center * CScreen::m_sWidthScale - CScreen::m_sWidthScale * 16.0f,
             CScreen::m_sHeightScale * 60.0f - CScreen::m_sHeightScale * 16.0f, 1.0f, 1.0f},
            {center * CScreen::m_sWidthScale + CScreen::m_sWidthScale * 16.0f,
             CScreen::m_sHeightScale * 60.0f - CScreen::m_sHeightScale * 16.0f, 1.0f, 1.0f},
            {center * CScreen::m_sWidthScale + CScreen::m_sWidthScale * 16.0f,
             CScreen::m_sHeightScale * 60.0f + CScreen::m_sHeightScale * 16.0f, 1.0f, 1.0f},
            {center * CScreen::m_sWidthScale - CScreen::m_sWidthScale * 16.0f,
             CScreen::m_sHeightScale * 60.0f + CScreen::m_sHeightScale * 16.0f, 1.0f, 1.0f}};
        COORD4 rightBase[4] = {
            {(640.0f - center) * CScreen::m_sWidthScale - CScreen::m_sWidthScale * 16.0f,
             CScreen::m_sHeightScale * 60.0f - CScreen::m_sHeightScale * 16.0f, 1.0f, 1.0f},
            {(640.0f - center) * CScreen::m_sWidthScale + CScreen::m_sWidthScale * 16.0f,
             CScreen::m_sHeightScale * 60.0f - CScreen::m_sHeightScale * 16.0f, 1.0f, 1.0f},
            {(640.0f - center) * CScreen::m_sWidthScale + CScreen::m_sWidthScale * 16.0f,
             CScreen::m_sHeightScale * 60.0f + CScreen::m_sHeightScale * 16.0f, 1.0f, 1.0f},
            {(640.0f - center) * CScreen::m_sWidthScale - CScreen::m_sWidthScale * 16.0f,
             CScreen::m_sHeightScale * 60.0f + CScreen::m_sHeightScale * 16.0f, 1.0f, 1.0f}};

        EAGL::Colour colors[4];
        // Zero initialization precedes all four opaque black writes.
        EAGL::Colour *dst = colors;
        for (int i = 0; i < 4; i++) {
            (dst++)->packed = 0;
        }
        colors[0].packed = 255;
        colors[1].packed = 255;
        colors[2].packed = 255;
        colors[3].packed = 255;
        icon->DrawQuadNoTex(leftBase, colors);
        icon->DrawQuadNoTex(rightBase, colors);
        _spritepolyvert left[4] = {{0,
                                    0,
                                    center * CScreen::m_sWidthScale - halfWidth,
                                    CScreen::m_sHeightScale * 60.0f - halfHeight,
                                    1.0f,
                                    {128, 128, 128, 255}},
                                   {1.0f,
                                    0,
                                    center * CScreen::m_sWidthScale + halfWidth,
                                    CScreen::m_sHeightScale * 60.0f - halfHeight,
                                    1.0f,
                                    {128, 128, 128, 255}},
                                   {1.0f,
                                    1.0f,
                                    center * CScreen::m_sWidthScale + halfWidth,
                                    CScreen::m_sHeightScale * 60.0f + halfHeight,
                                    1.0f,
                                    {128, 128, 128, 255}},
                                   {0,
                                    1.0f,
                                    center * CScreen::m_sWidthScale - halfWidth,
                                    CScreen::m_sHeightScale * 60.0f + halfHeight,
                                    1.0f,
                                    {128, 128, 128, 255}}};
        _spritepolyvert right[4] = {{0,
                                     0,
                                     (640.0f - center) * CScreen::m_sWidthScale - halfWidth,
                                     CScreen::m_sHeightScale * 60.0f - halfHeight,
                                     1.0f,
                                     {128, 128, 128, 255}},
                                    {1.0f,
                                     0,
                                     (640.0f - center) * CScreen::m_sWidthScale + halfWidth,
                                     CScreen::m_sHeightScale * 60.0f - halfHeight,
                                     1.0f,
                                     {128, 128, 128, 255}},
                                    {1.0f,
                                     1.0f,
                                     (640.0f - center) * CScreen::m_sWidthScale + halfWidth,
                                     CScreen::m_sHeightScale * 60.0f + halfHeight,
                                     1.0f,
                                     {128, 128, 128, 255}},
                                    {0,
                                     1.0f,
                                     (640.0f - center) * CScreen::m_sWidthScale - halfWidth,
                                     CScreen::m_sHeightScale * 60.0f + halfHeight,
                                     1.0f,
                                     {128, 128, 128, 255}}};

        icon->DrawPoly(left, 4, CSprite::Polygon);
        icon->DrawPoly(right, 4, CSprite::Polygon);
    }
    context->EndDraw();
    WaitScreen();
}

void CStaticScreen::StopLoading() {
    if (progressBar) {
        delete progressBar;
        progressBar = 0;
    }
    if (icon) {
        delete icon;
        icon = 0;
    }
}

void CStaticScreen::DrawLoadingText() {
    char *data = (char *)TLT_LoadFileFromLevelBigFile("objFont.gfn", 0);
    CFont *font = new ("source/shell/StaticScreen.cpp:587") CFont(data);
    font->SetColor(CColor(95, 95, 95, 255));
    font->SetScale(CScreen::m_sWidthScale, CScreen::m_sHeightScale);
    const char *text = g_pPopUpMessageHandler->tables[0].GetString(1);
    CDrawContext *context = screen->GetOrthographicDrawContext();
    for (int i = 3; i > 0; i--) {
        context->BeginDraw(true);
        font->DrawText(55.0f, CScreen::m_sHeightScale * 390.0f, text);
        context->EndDraw();
        WaitScreen();
    }
    delete font;
}
