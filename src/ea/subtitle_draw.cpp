// AI-assisted GR8E69 reconstruction. See docs/research/movie-playback.md.
#include "RcmpSubtitle.h"
#include "EAGLDraw.h"
#include "EAShape.h"
#include "Font.h"

extern "C" float floorf(float);
COORD4 Coord(float, float, float, float);
static const float center[] __attribute__((section(".rodata.center"))) = {0.5f};

static inline EAGL::Colour White() {
    EAGL::Colour white;
    white.packed = 0xffffffff;
    return white;
}

static inline const COORD3 &Position(const COORD4 &p) {
    return (const COORD3 &)p;
}

static inline const COORD2 &UV(const COORD4 &p) {
    return (const COORD2 &)p;
}

namespace RCMP {
void VD_SUBTITLE::Draw(EAGL::DrawTextured *draw, AV_SUBTITLE *line) {
    if (!line || !data || !font || !line->source)
        return;

    unsigned int oldColor = font->color;
    font->color = (line->r << 24) | (line->g << 16) | (line->b << 8) | line->a;
    float oldScale = font->scaleX;
    float dx, dy, sx, sy;
    GetPos(&dx, &dy);
    GetScale(&sx, &sy);
    font->scaleX = sx;
    font->scaleY = sy;
    float left = line->posX;
    float top = line->posY;
    left += dx;
    top += dy;
    float w = line->width;
    float h = line->height;
    w *= sx;
    h *= sy;
    if (shapes && line->texture) {
        EAGL::TAR *texture = line->texture;
        const SHAPE *shape = texture->GetShape();
        const EAShapeChunk *image = (const EAShapeChunk *)shape;
        float x0 = (int)(image->flags << 4) >> 20;
        float y0 = (int)(image->flags << 20) >> 20;
        float imageWidth = image->width * sx;
        float imageHeight = image->height * sy;
        const int *points = SHAPE_hotspots(shape);
        // The texture path assumes a hotspot chunk. Its count precedes the points.
        if (points[-1] == 2) {
            left = points[0];
            top = points[1];
            w = points[2] - points[0];
            h = points[3] - points[1];
            left = (left - x0) * sx + x0 + dx;
            top = (top - y0) * sy + y0 + dy;
            w *= sx;
            h *= sy;
        }

        x0 += dx;
        y0 += dy;
        float z = font->depth;
        float one = 1.0f;
        EAGL::GeoPrimState *state = draw->GetState();
        EAGL::TransparencyMethod previous;
        state->GetTransparencyMethod(previous);
        state->SetTransparencyMethod(EAGL::TM_ALPHA);
        state->SetAlphaBlendMode(EAGL::ABM_BLEND);
        draw->SetTexture(texture);
        draw->Begin(EAGL::PRIMITIVE_TRIANGLE_STRIP);
        draw->AddVertex(Position(Coord(x0, y0, z, one)), White(),
                        UV(Coord(0.0f, 0.0f, one, one)));
        draw->AddVertex(Position(Coord(x0, y0 + imageHeight, z, one)), White(),
                        UV(Coord(0.0f, one, one, one)));
        draw->AddVertex(Position(Coord(x0 + imageWidth, y0, z, one)), White(),
                        UV(Coord(one, 0.0f, one, one)));
        draw->AddVertex(Position(Coord(x0 + imageWidth, y0 + imageHeight, z, one)), White(),
                        UV(Coord(one, one, one, one)));
        draw->End();
        draw->InternalFlush();
        state->SetTransparencyMethod(previous);
        state->SetAlphaBlendMode(EAGL::ABM_OFF);
    }

    const unsigned short *wide = 0;
    const unsigned char *narrow = 0;
    float xOffset, yOffset, width, height;
    if (wideText) {
        wide = (const unsigned short *)line->source;
        if (line->wrapped)
            wide = (const unsigned short *)line->wrapped;
        FONT_getrectw(font, wide, &xOffset, &yOffset, &width, &height);
    } else {
        narrow = (const unsigned char *)line->source;
        if (line->wrapped)
            narrow = (const unsigned char *)line->wrapped;
        FONT_getrecta(font, narrow, &xOffset, &yOffset, &width, &height);
    }
    float x, y;
    switch (line->justifyX) {
    case 0:
        x = left + xOffset;
        break;
    case 3:
        x = left + xOffset + w - width;
        break;
    case 2:
    default:
        x = floorf(left + xOffset + (w - width) * center[0]);
        break;
    }
    switch (line->justifyY) {
    case 1:
        y = top + yOffset;
        break;
    case 4:
        y = top + yOffset + h - height;
        break;
    case 2:
    default:
        y = floorf(top + yOffset + (h - height) * center[0]);
        break;
    }
    if (wideText)
        FONT_drawtextw(font, x, y, wide);
    else
        FONT_drawtexta(font, x, y, narrow);
    // Both saved scales come from scaleX in GR8E69.
    font->scaleX = oldScale;
    font->scaleY = oldScale;
    font->color = oldColor;
}
}
