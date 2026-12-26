// AI-assisted reconstruction from GR8E69 sprite.cpp: textured and plain 2D quads and polygons. See docs/Rendering.md.
#include "profile.h"
#include <map>
#include "EAGLGCBuffer.h"
#include "SpriteDraw.h"
#include "EAGLDrawObject.h"
#include "OffsetPtr.h"
#include "Toilet.h"
#include <math.h>

void *TLT_LoadFileNormal(const char *, int *, int);
void TLT_CloseFile(void *);
void DebugMsg(const char *, ...);

static CScreen *g_pScreen = 0;
static float unknown_802c1bcc[3] = {1.0f, 0.0f, 0.0f};
static EAGL::DrawTextured *pEaglDrawTex = 0;
static EAGL::DrawGouraud *pEaglDraw = 0;

// Stand-in: the linker removed an unused function that held these names in this order. Which shape type each one belongs
// to is unknown.
static const char *RemovedShapeTypeName(int type) {
    switch (type) {
    case 0:
        return "SHP_TYPE_4BPP";
    case 1:
        return "SHP_TYPE_8BPP";
    case 2:
        return "SHP_TYPE_16BPP";
    case 3:
        return "SHP_TYPE_24BPP";
    case 4:
        return "SHP_TYPE_32BPP";
    case 5:
        return "SHP_TYPE_CLUT16";
    case 6:
        return "SHP_TYPE_CLUT32";
    case 7:
        return "SHP_TYPE_NAME";
    case 8:
        return "SHP_TYPE_HOTSPOT";
    case 9:
        return "SHP_TYPE_COMMENT";
    default:
        return "SHP_TYPE_UNKNOWN";
    }
}

CSprite::CSprite(ShapeFile *shape) {
    Init(shape);
}

CSprite::CSprite(const char *name, ESpriteLoadType type) {
    file = 0;
    texture = 0;
    scaleVertical = 0;
    scaleHorizontal = 0;
    if (name) {
        int size;
        void *loaded;
        switch (type) {
        case 1:
        default:
            loaded = TLT_LoadFileFromLevelBigFile(name, &size);
            break;
        case 2:
            loaded = TLT_LoadFileNormal(name, &size, 0);
            break;
        }
        if (!loaded) {
            DebugMsg("CSprite::CSprite(%s):  TLT_LoadFile... FAILED!!!\n", name);
        } else {
            texture = 0;
            file = (ShapeFile *)loaded;
            Init((ShapeFile *)loaded);
        }
    }
}

CSprite::~CSprite() {
    if (file) {
        TLT_CloseFile(file);
        file = 0;
    }
    if (ownsTexture && texture)
        delete texture;
}

// Stand-ins: .rodata holds 1.0 and then the label of an allocation here, which no surviving function uses. A function's
// strings come before its floats, so the linker removed at least two functions. What they did is unknown.
static float RemovedFunction1() { return 1.0f; }
static void *RemovedFunction2() { return DWI_alloc("source/gfx/sprite.cpp:375", sizeof(CSprite), 1024); }

void CSprite::InitClass(CScreen *screen) {
    g_pScreen = screen;
    pEaglDrawTex = new EAGL::DrawTextured;
    pEaglDrawTex->Init();
    EAGL::GeoPrimState *state = pEaglDrawTex->GetState();
    state->SetTransparencyMethod(EAGL::TM_ALPHA);
    state->SetAlphaBlendMode(EAGL::ABM_BLEND);
    state->SetDepthTestMethod((EAGL::DepthTestMethod)7);
    state->SetAlphaCompareValue(0);
    state->SetAlphaTestEnable(false);
    state->SetAlphaTestMethod((EAGL::AlphaTestMethod)7);
    pEaglDraw = new EAGL::DrawGouraud;
    pEaglDraw->Init();
    state = pEaglDraw->GetState();
    state->SetTransparencyMethod(EAGL::TM_ALPHA);
    state->SetAlphaBlendMode(EAGL::ABM_BLEND);
    state->SetDepthTestMethod((EAGL::DepthTestMethod)7);
    state->SetAlphaTestMethod((EAGL::AlphaTestMethod)7);
}
void CSprite::ShutdownClass() {
    g_pScreen = 0;
    pEaglDraw->~DrawGouraud();
    pEaglDrawTex->~DrawTextured();
    pEaglDraw = 0;
    pEaglDrawTex = 0;
}
void CSprite::Init(ShapeFile *input) {
    SHAPE *shape = input->first;
    offsetPtr(shape, (int)input);
    texture = new EAGL::TAR(shape);
    texture->SetClampMode((EAGL::ClampMode)0);
    ownsTexture = 1;
    scaleVertical = 0;
    scaleHorizontal = 0;
    static int count = 0;
    count++;
    width = ShapeHeader(shape).width;
    height = ShapeHeader(shape).height;
    scaleX = 1.0f;
    scaleY = 1.0f;
}

static COORD4 Coord(float x, float y, float z) {
    COORD4 out;
    out.x = x;
    out.y = y;
    out.z = z;
    out.w = 1.0f;
    return out;
}
static EAGL::Colour Color(const CColor &c) {
    EAGL::Colour out;
    out.packed = (c.r << 24) | (c.g << 16) | (c.b << 8) | c.a;
    return out;
}

COORD4 CSprite::STQ(float s, float t) const {
    COORD4 coord;
    coord.x = s * scaleX;
    coord.y = t * scaleY;
    coord.z = 1.0f;
    coord.w = 1.0f;
    return coord;
}

COORD4 CSprite::STQ(const _spritepolyvert &vertex) const {
    COORD4 coord;
    coord.x = vertex.u * scaleX;
    coord.y = vertex.v * scaleY;
    coord.z = 1.0f;
    coord.w = 1.0f;
    return coord;
}

static COORD4 Coord(const _spritepolyvert &v) {
    COORD4 out;
    out.x = v.x;
    out.y = v.y;
    out.z = v.z;
    out.w = 1.0f;
    return out;
}
static EAGL::Colour Color(const _spritepolyvert &v) {
    EAGL::Colour out;
    out.packed = (v.color.r << 24) | (v.color.g << 16) | (v.color.b << 8) | v.color.a;
    return out;
}

static inline float MapPixel(float value, float scale, float offset) {
    return floorf(value * scale + offset + 0.5f);
}
inline float CSprite::ScaleX(float x) const {
    return scaleHorizontal ? MapPixel(x, CScreen::m_2dXScale, CScreen::m_2dXDisp) : x;
}
inline float CSprite::ScaleY(float y) const {
    return scaleVertical ? MapPixel(y, CScreen::m_2dYScale, CScreen::m_2dYDisp) : y;
}

static inline void AddSpriteVertex(EAGL::DrawTextured *const &draw, const COORD4 &point,
                                   const EAGL::Colour &colour, const COORD4 &t) {
    draw->AddVertex(*(const COORD3 *)&point, colour, *(const COORD2 *)&t);
}
void CSprite::Draw(float x, float y, CColor color) {
    if (!CanDrawSprite(1)) {
        return;
    }
    float ws = CScreen::m_sWidthScale, hs = CScreen::m_sHeightScale;
    pEaglDrawTex->SetTexture(texture);
    pEaglDrawTex->Begin(EAGL::PRIMITIVE_TRIANGLE_STRIP);
    AddSpriteVertex(pEaglDrawTex, Coord(ScaleX(x), ScaleY(y), 1.0f),
                    Color(color), STQ(0.0f, 0.0f));
    AddSpriteVertex(pEaglDrawTex, 
        Coord(ScaleX(x + width * ws), ScaleY(y), 1.0f),
        Color(color), STQ(1.0f, 0.0f));
    AddSpriteVertex(pEaglDrawTex, 
        Coord(ScaleX(x), ScaleY(y + height * hs), 1.0f),
        Color(color), STQ(0.0f, 1.0f));
    AddSpriteVertex(pEaglDrawTex, Coord(ScaleX(x + width * ws),
                          ScaleY(y + height * hs), 1.0f),
                    Color(color), STQ(1.0f, 1.0f));
    pEaglDrawTex->End();
    pEaglDrawTex->InternalFlush();
}

bool IsQuadFullScreen(COORD4 *positions) {
    // The first three tests reject values >= epsilon. The last accepts only values below it.
    if (!(fabs(positions[0].x) >= 0.0001) && !(fabs(positions[0].y) >= 0.0001) &&
        !(fabs(positions[2].x - (int)CScreen::m_sWidth) >= 0.0001) &&
        fabs(positions[2].y - CScreen::m_sHeight) < 0.0001) {
        return true;
    }
    return false;
}

static EAGL::PrimitiveType eaglPrimType[6] = {(EAGL::PrimitiveType)184, (EAGL::PrimitiveType)168, (EAGL::PrimitiveType)176,
                                              (EAGL::PrimitiveType)144, (EAGL::PrimitiveType)152, (EAGL::PrimitiveType)160};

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
