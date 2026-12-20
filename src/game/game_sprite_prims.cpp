// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "SpriteDraw.h"
static inline float MapPixel(float value, float scale, float offset) {
    return floorf(value * scale + offset + 0.5f);
}
inline float CSprite::ScaleX(float x) const {
    return scaleHorizontal ? MapPixel(x, CScreen::m_2dXScale, CScreen::m_2dXDisp) : x;
}
inline float CSprite::ScaleY(float y) const {
    return scaleVertical ? MapPixel(y, CScreen::m_2dYScale, CScreen::m_2dYDisp) : y;
}

extern bool IsQuadFullScreen(COORD4 *);

static inline void AddSpriteVertex(EAGL::DrawTextured *const &draw, const COORD4 &point,
                                   const EAGL::Colour &colour, const COORD4 &t) {
    draw->AddVertex(*(const COORD3 *)&point, colour, *(const COORD2 *)&t);
}
void CSprite::DrawQuad(COORD4 *positions, EAGL::Colour *colours, COORD2 *coords) {
    if (!CanDrawSprite(4)) {
        return;
    }
    pEaglDrawTex->SetTexture(texture);
    pEaglDrawTex->Begin(EAGL::PRIMITIVE_TRIANGLE_STRIP);
    COORD4 point;
    int index;
    int order[] = {0, 1, 3, 2};
    bool scale = scaleVertical || scaleHorizontal;
    if (!scale || IsQuadFullScreen(positions)) {
        for (int i = 0; i < 4; i++) {
            index = order[i];
            AddSpriteVertex(pEaglDrawTex, positions[index], colours[index],
                            STQ(coords[index].x, coords[index].y));
        }
    } else {
        for (int i = 0; i < 4; i++) {
            index = order[i];
            point = positions[index];
            point.x = ScaleX(point.x);
            point.y = ScaleY(point.y);
            AddSpriteVertex(pEaglDrawTex, point, colours[index], STQ(coords[index].x, coords[index].y));
        }
    }
    pEaglDrawTex->End();
    pEaglDrawTex->InternalFlush();
}
extern COORD4 Coord(const _spritepolyvert &);
extern EAGL::Colour Color(const _spritepolyvert &);
void CSprite::DrawPoly(_spritepolyvert *v, int count, EPolyPrimType type) {
    if (!texture) {
        return;
    }
    if (!CanDrawSprite(count)) {
        return;
    }
    pEaglDrawTex->SetTexture(texture);
    COORD4 a, b;
    if (type != Polygon) {
        pEaglDrawTex->Begin(eaglPrimType[type]);
        for (int i = 0; i < count; i++) {
            a = Coord(v[i]);
            a.x = ScaleX(a.x);
            a.y = ScaleY(a.y);
            AddSpriteVertex(pEaglDrawTex, a, Color(v[i]), STQ(v[i]));
        }
    } else {
        pEaglDrawTex->Begin(eaglPrimType[Strip]);
        // Alternate ends to form a strip. An odd vertex count leaves the middle point.
        int i = 0, j = count - 1;
        for (; i < j; i++, j--) {
            a = Coord(v[i]);
            b = Coord(v[j]);
            a.x = ScaleX(a.x);
            a.y = ScaleY(a.y);
            b.x = ScaleX(b.x);
            b.y = ScaleY(b.y);
            AddSpriteVertex(pEaglDrawTex, a, Color(v[i]), STQ(v[i]));
            AddSpriteVertex(pEaglDrawTex, b, Color(v[j]), STQ(v[j]));
        }
        if (i == j) {
            a = Coord(v[i]);
            a.x = ScaleX(a.x);
            a.y = ScaleY(a.y);
            AddSpriteVertex(pEaglDrawTex, a, Color(v[i]), STQ(v[i]));
        }
    }
    pEaglDrawTex->End();
    pEaglDrawTex->InternalFlush();
}
static inline void AddSpriteVertex(EAGL::DrawGouraud *const &draw, const COORD4 &point,
                                   const EAGL::Colour &colour) {
    draw->AddVertex(*(const COORD3 *)&point, colour);
}
void CSprite::DrawPolyNoTex(_spritepolyvert *v, int count, EPolyPrimType type) {

    if (!CanDrawSprite(count)) {
        return;
    }

    if (type != Polygon) {
        pEaglDraw->Begin(eaglPrimType[type]);
        for (int i = 0; i < count; i++) {
            AddSpriteVertex(pEaglDraw, Coord(v[i]), Color(v[i]));
        }
    } else {
        pEaglDraw->Begin(eaglPrimType[Strip]);
        // Alternate ends to form a strip. An odd vertex count leaves the middle point.
        int i = 0, j = count - 1;
        for (; i < j; i++, j--) {
            AddSpriteVertex(pEaglDraw, Coord(v[i]), Color(v[i]));
            AddSpriteVertex(pEaglDraw, Coord(v[j]), Color(v[j]));
        }
        if (i == j) {
            AddSpriteVertex(pEaglDraw, Coord(v[i]), Color(v[i]));
        }
    }
    pEaglDraw->End();
    pEaglDraw->InternalFlush();
}

void CSprite::DrawQuadNoTex(COORD4 *positions, EAGL::Colour *colours) {
    if (!CanDrawSprite(4)) {
        return;
    }

    pEaglDraw->Begin(EAGL::PRIMITIVE_TRIANGLE_STRIP);
    int index;
    int order[] = {0, 1, 3, 2};
    bool scale = scaleVertical || scaleHorizontal;
    if (!scale || IsQuadFullScreen(positions)) {
        for (int i = 0; i < 4; i++) {
            index = order[i];
            AddSpriteVertex(pEaglDraw, positions[index], colours[index]);
        }
    } else {
        for (int i = 0; i < 4; i++) {
            index = order[i];
            COORD4 point = positions[index];
            point.x = ScaleX(point.x);
            point.y = ScaleY(point.y);
            AddSpriteVertex(pEaglDraw, point, colours[index]);
        }
    }
    pEaglDraw->End();
    pEaglDraw->InternalFlush();
}