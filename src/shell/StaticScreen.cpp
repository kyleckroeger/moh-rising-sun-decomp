// StaticScreen.cpp: the loading screen. StartLoading picks the picture for a level and mission, by the profile's language
// where it applies, and each draw is done twice, once per frame buffer.
// See docs/Rendering.md.
#include "profile.h"
#include <map>
#include "MoviePlayerAlloc.h" // Inferred: its allocation label is the empty string the file starts with.
#include "GameSettings.h"
#include "Screen.h"
#include "LoadingScreenDrawing.h"
#include <stdio.h>
#include "DrawContext.h"
#include "DwiNew.h"
#include <math.h>
#include "Font.h"
#include "Objectives.h"
#include "Toilet.h"
#include "FengColour.h"

CStaticScreen::CStaticScreen() {
    screen = 0;
    progressBar = 0;
    icon = 0;
    frame = 0;
    state = 0;
    intro = LevelIntro;
}

CStaticScreen::~CStaticScreen() {
    if (icon)
        delete icon;
    if (progressBar)
        delete progressBar;
    if (state)
        delete state;
}

void CStaticScreen::Init(CScreen *newScreen) {
    StaticScreenState *current = state;
    screen = newScreen;
    if (!current) {
        state = (StaticScreenState *)DWI_alloc("source/shell/StaticScreen.cpp:109", 16, 1024);
        state->unknown0c = 0;
        name[0] = 0;
    }
}

void CStaticScreen::StartLoading(int level, int mission, ELanguages language, bool flag) {
    if (g_GameSettings.skuType == 1) {
        switch (*(int *)g_GameSettings.profile) {
        case 2:
            if (level == 1 && mission == 16 && !flag)
                sprintf(name, "data\\loading\\spa\\return.gsh");
            else
                sprintf(name, "data\\loading\\%d\\spa\\load%d_%d.gsh", level, level, mission);
            break;
        case 3:
            if (level == 1 && mission == 16 && !flag)
                sprintf(name, "data\\loading\\it\\return.gsh");
            else
                sprintf(name, "data\\loading\\%d\\it\\load%d_%d.gsh", level, level, mission);
            break;
        case 6:
            if (level == 1 && mission == 16 && !flag)
                sprintf(name, "data\\loading\\nl\\return.gsh");
            else
                sprintf(name, "data\\loading\\%d\\nl\\load%d_%d.gsh", level, level, mission);
            break;
        case 7:
            if (level == 1 && mission == 16 && !flag)
                sprintf(name, "data\\loading\\sw\\return.gsh");
            else
                sprintf(name, "data\\loading\\%d\\sw\\load%d_%d.gsh", level, level, mission);
            break;
        case 8:
            if (level == 1 && mission == 16 && !flag)
                sprintf(name, "data\\loading\\dm\\return.gsh");
            else
                sprintf(name, "data\\loading\\%d\\dm\\load%d_%d.gsh", level, level, mission);
            break;
        default:
            if (level == 1 && mission == 16 && !flag)
                sprintf(name, "data\\loading\\return.gsh");
            else
                sprintf(name, "data\\loading\\%d\\load%d_%d.gsh", level, level, mission);
            break;
        }
    } else {
        if (level == 1 && mission == 16)
            sprintf(name, "data\\loading\\return.gsh");
        else
            sprintf(name, "data\\loading\\%d\\load%d_%d.gsh", level, level, mission);
    }
    progressBar = new ("source/shell/StaticScreen.cpp:213") CSprite("data\\loading\\loadbar.gsh", (CSprite::ESpriteLoadType)2);
    icon = new ("source/shell/StaticScreen.cpp:214") CSprite("data\\loading\\medal.gsh", (CSprite::ESpriteLoadType)2);
    frame = 0;
}

void CStaticScreen::DrawScreensFull() {
    CSprite sprite(name, (CSprite::ESpriteLoadType)2);
    screen->SetClear(false);
    DrawLoadingScreenFull(sprite);
    DrawLoadingScreenFull(sprite);
}

void CStaticScreen::DrawLoadingScreenFull(CSprite &sprite) {
    screen->GetOrthographicDrawContext()->BeginDraw(true);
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
    screen->GetOrthographicDrawContext()->EndDraw();
    WaitScreen();
}

void CStaticScreen::DrawScreens() {
    CSprite sprite(name, (CSprite::ESpriteLoadType)2);
    screen->SetClear(false);
    DrawLoadingScreen(sprite);
    DrawLoadingScreen(sprite);
}

void CStaticScreen::DrawLoadingScreen(CSprite &sprite) {
    screen->GetOrthographicDrawContext()->BeginDraw(true);
    float width = CScreen::m_sWidth;
    float height = CScreen::m_sHeight;
    _spritepolyvert quad[4] = {{0, 0, 0, 0, 1.0f, {128, 128, 128, 255}},
                               {1.0f, 0, width, 0, 1.0f, {128, 128, 128, 255}},
                               {1.0f, 1.0f, width, height, 1.0f, {128, 128, 128, 255}},
                               {0, 1.0f, 0, height, 1.0f, {128, 128, 128, 255}}};
    _spritepolyvert *vertices = quad;
    sprite.DrawPoly(vertices, 4, CSprite::Polygon);
    screen->GetOrthographicDrawContext()->EndDraw();
    WaitScreen();
}

// Stand-ins for two functions the original linker dropped: between the constants of DrawLoadingScreen and
// DrawLoadingProgress the pool holds FLT_MAX, 0 and then 0, 128, FLT_MAX, 1 and both integer conversion constants.
// What the functions did is unknown.
float RemovedFunction1(float x) { return x < 340282346638528859811704183484516925440.0f ? x : 0.0f; }
float RemovedFunction2(float x, unsigned int width, int height) {
    if (x > 0.0f) x += 128.0f;
    if (x < 340282346638528859811704183484516925440.0f) x += 1.0f;
    return x + (float)width + (float)height;
}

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

        FengColour colors[4]; // Its constructor clears them first.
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
