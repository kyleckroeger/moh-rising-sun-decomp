// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "SpriteDraw.h"
// This literal immediately precedes the aligned float and double pool.
static const float pixelCenter[1] __attribute__((section(".rodata.half"))) = {0.5f};
static inline float SpriteScaleX(float x, int scale) {
    return scale ? floorf(x * CScreen::m_2dXScale + CScreen::m_2dXDisp + pixelCenter[0]) : x;
}
static inline float SpriteScaleY(float y, int scale) {
    return scale ? floorf(y * CScreen::m_2dYScale + CScreen::m_2dYDisp + pixelCenter[0]) : y;
}

extern COORD4 Coord(float, float, float);
extern EAGL::Colour Color(const CColor &);
static inline void AddSpriteVertex(const COORD4 &point, const EAGL::Colour &colour, const COORD4 &t) {
    pEaglDrawTex->AddVertex(*(const COORD3 *)&point, colour, *(const COORD2 *)&t);
}
void CSprite::Draw(float x, float y, CColor color) {
    if (!CanDrawSprite(1)) {
        return;
    }
    float ws = CScreen::m_sWidthScale, hs = CScreen::m_sHeightScale;
    pEaglDrawTex->SetTexture(texture);
    pEaglDrawTex->Begin(EAGL::PRIMITIVE_TRIANGLE_STRIP);
    AddSpriteVertex(Coord(SpriteScaleX(x, scaleHorizontal), SpriteScaleY(y, scaleVertical), 1.0f),
                    Color(color), STQ(0.0f, 0.0f));
    AddSpriteVertex(
        Coord(SpriteScaleX(x + width * ws, scaleHorizontal), SpriteScaleY(y, scaleVertical), 1.0f),
        Color(color), STQ(1.0f, 0.0f));
    AddSpriteVertex(
        Coord(SpriteScaleX(x, scaleHorizontal), SpriteScaleY(y + height * hs, scaleVertical), 1.0f),
        Color(color), STQ(0.0f, 1.0f));
    AddSpriteVertex(Coord(SpriteScaleX(x + width * ws, scaleHorizontal),
                          SpriteScaleY(y + height * hs, scaleVertical), 1.0f),
                    Color(color), STQ(1.0f, 1.0f));
    pEaglDrawTex->End();
    pEaglDrawTex->InternalFlush();
}