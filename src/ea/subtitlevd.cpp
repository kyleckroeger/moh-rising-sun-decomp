// The movie player's subtitles on the screen (subtitlevd.cpp): their shapes, wrapped texts and drawing.
// AI-assisted reconstruction from GR8E69. See docs/Loading.md and docs/research/movie-playback.md.
#include "EAGLTransform.h"
#include "RcmpSubtitle.h"
#include "TARExtension.h"
#include "EAGLDraw.h"
#include "EAShape.h"
#include "FontLibrary.h"
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"

// Four returned floats. COORD4 describes the observed aggregate.
static COORD4 Coord(float x, float y, float z, float w) {
    COORD4 result;
    result.x = x;
    result.y = y;
    result.z = z;
    result.w = w;
    return result;
}

namespace RCMP {
VD_SUBTITLE::VD_SUBTITLE()
    : x(0.0f), y(0.0f), scaleX(1.0f), scaleY(1.0f), data(0), font(0), shapes(0), array(0), tars(0), tarCount(0), wideText(0) {}

VD_SUBTITLE::~VD_SUBTITLE() {
    DeleteTars();
    DeleteWrappedStrings();
}

void VD_SUBTITLE::DeleteTars() {
    if (tars) {
        for (unsigned int i = 0; i < tarCount; i++) {
            if (tars[i])
                delete tars[i];
        }
        if (tars)
            delete[] tars;
        tarCount = 0;
        tars = 0;
    }
}

void VD_SUBTITLE::CreateTars() {
    if (shapes) {
        int count = shapes->count;
        tarCount = count;
        tars = new EAGL::TAR *[count];
        for (int i = 0; i < count; i++) {
            ShapeTable *table = shapes;
            const SHAPE *shape = (const SHAPE *)((char *)table + (&table->entries[i])->offset);
            tars[i] = new (EAGLInternal::EAGLMalloc(sizeof(EAGL::TAR), 0)) EAGL::TAR(shape);
        }
    }
}

void VD_SUBTITLE::DeleteWrappedStrings() {
    if (array) {
        for (unsigned int i = 0; i < array->GetNumberOfSubtitle(); i++) {
            AV_SUBTITLE *subtitle = array->GetSubtitle(i);
            if (subtitle->wrapped) {
                rcmp_sys.release(subtitle->wrapped);
                subtitle->wrapped = 0;
            }
        }
    }
}
}

extern "C" {
unsigned int LOCALE_getstate(void *, int);
void *LOCALE_getstr(void *, int);
const int *SHAPE_hotspots(const SHAPE *);
}

namespace RCMP {
// Reconstruct the same unscaled rectangle as Draw. Wrapping consumes only its width.
static inline void GetSubtitleBounds(const AV_SUBTITLE *line, const ShapeTable *shapes,
                                     float &left, float &top, float &width, float &height) {
    left = line->posX;
    top = line->posY;
    width = line->width;
    height = line->height;

    if (!shapes || !line->texture) return;
    const int *points = SHAPE_hotspots(line->texture->GetShape());
    if (points[-1] != 2) return;

    int x = points[0];
    int y = points[1];
    int right = points[2];
    int bottom = points[3];
    left = x;
    top = y;
    width = right - x;
    height = bottom - y;
}

void VD_SUBTITLE::CreateWrappedStrings() {
    for (unsigned int i = 0; i < array->GetNumberOfSubtitle(); i++) {
        AV_SUBTITLE *subtitle = array->GetSubtitle(i);
        if (subtitle->shapeIndex < tarCount)
            subtitle->texture = tars[subtitle->shapeIndex];
        else
            subtitle->texture = 0;
        float left, top, width, height;
        GetSubtitleBounds(subtitle, shapes, left, top, width, height);

        if (wideText) {
            bool owned = false;
            unsigned short *wrapped = 0;
            unsigned short *text = 0;
            unsigned int id = subtitle->strID;
            if (id < LOCALE_getstate(data, 2)) {
                text = (unsigned short *)LOCALE_getstr(data, subtitle->strID);
                WordWrapString(font, width, text, &wrapped, &owned);
                if (!owned)
                    wrapped = 0;
            }
            subtitle->source = text;
            subtitle->wrapped = wrapped;
        } else {
            bool owned = false;
            char *wrapped = 0;
            char *text = 0;
            unsigned int id = subtitle->strID;
            if (id < LOCALE_getstate(data, 2)) {
                text = (char *)LOCALE_getstr(data, subtitle->strID);
                WordWrapString(font, width, text, &wrapped, &owned);
                if (!owned)
                    wrapped = 0;
            }
            subtitle->source = text;
            subtitle->wrapped = wrapped;
        }
    }
}
}

namespace RCMP {
void VD_SUBTITLE::Init(void *newData, bool newWideText, FONT *newFont, void *shapeFile, AV_SUBTITLE_ARRAY *newArray) {
    DeleteTars();
    DeleteWrappedStrings();
    wideText = newWideText;
    data = newData;
    font = newFont;
    array = newArray;
    shapes = (ShapeTable *)shapeFile;
    CreateTars();
    CreateWrappedStrings();
}
}

// A stand-in for a removed function (or several): the pool holds these constants and a signed conversion here.
void RemovedFunction(float *out, int value) {
    out[0] = 0.0f;
    out[1] = 0.8f;
    out[2] = value;
    out[3] = 640.0f;
    out[4] = 480.0f;
    out[5] = 20.0f;
    out[6] = 0.75f;
}

extern "C" float floorf(float);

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
        x = floorf(left + xOffset + (w - width) * 0.5f);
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
        y = floorf(top + yOffset + (h - height) * 0.5f);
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

void VD_SUBTITLE::GetPos(float *outX, float *outY) {
    *outX = x;
    *outY = y;
}

void VD_SUBTITLE::SetScale(float newX, float newY) {
    scaleX = newX;
    scaleY = newY;
}

void VD_SUBTITLE::GetScale(float *outX, float *outY) {
    *outX = scaleX;
    *outY = scaleY;
}
}
