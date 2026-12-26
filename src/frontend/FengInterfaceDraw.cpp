// FengInterface.cpp's transforms, drawing and debug prints: its third part. See FengInterface.cpp for why the file is in parts.
#include "FEString.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "FEImage.h"
#include "FEGroup.h"
#include "FengInterface.h"
#include "Screen.h"
#include "Shell.h"
#include "FEColor.h"
#include "FengImage.h"
#include "Color.h"

void CFengInterface::GenerateXformMatrix(EAGL::Transform *transform, FEObjData *data, unsigned short parent) {
    transform->BuildScale(data->scale.x, data->scale.y, data->scale.z, 1.0f);
    transform->AppendTranslate(data->position.x, data->position.y, data->position.z);
    if (parent) {
        transform->PostMult(contexts[parent].transform);
    }
}

// DrawPoly's type tag. This route fills position and color only.
struct _spritepolyvert {
    float s, t, x, y, z;
    unsigned char r, g, b, a;
};

void CFengInterface::Render(FESimpleImage *image) {
    FEObjData *data = (FEObjData *)image->data;
    _spritepolyvert corners[4];
    corners[0].x = -0.5f; corners[0].y = -0.5f; corners[0].z = 0.0f;
    corners[1].x =  0.5f; corners[1].y = -0.5f; corners[1].z = 0.0f;
    corners[2].x =  0.5f; corners[2].y =  0.5f; corners[2].z = 0.0f;
    corners[3].x = -0.5f; corners[3].y =  0.5f; corners[3].z = 0.0f;
    EAGL::Transform transform;
    GenerateXformMatrix(&transform, data, image->renderContext);
    transform.PostMult(viewTransform);
    FEColor *color = (FEColor *)data;
    for (int i = 0; i <= 3; ++i) {
        COORD4 point;
        point.x = corners[i].x;
        point.y = corners[i].y;
        point.z = corners[i].z;
        point.w = 1.0f;
        transform.TransformPoint(point, point);
        corners[i].x = point.x;
        corners[i].y = point.y;
        corners[i].z = point.z;
        corners[i].r = color->r;
        corners[i].g = color->g;
        corners[i].b = color->b;
        corners[i].a = color->a;
    }
    CSprite::DrawPolyNoTex(corners, 4, CSprite::Polygon);
}

void CFengInterface::RenderImage(FEImage *image) {
    CSprite *sprite = (CSprite *)image->resourceData;
    if (!sprite) {
        printf("RenderImage: NULL sprite!\n");
        return;
    }

    ImageData *data = (ImageData *)image->data;
    COORD4 points[4];
    points[0].x = -0.5f; points[0].y = -0.5f; points[0].z = 0.0f; points[0].w = 1.0f;
    points[1].x =  0.5f; points[1].y = -0.5f; points[1].z = 0.0f; points[1].w = 1.0f;
    points[2].x =  0.5f; points[2].y =  0.5f; points[2].z = 0.0f; points[2].w = 1.0f;
    points[3].x = -0.5f; points[3].y =  0.5f; points[3].z = 0.0f; points[3].w = 1.0f;
    EAGL::Transform transform;
    GenerateXformMatrix(&transform, data, image->renderContext);
    transform.PostMult(viewTransform);
    for (int i = 0; i <= 3; ++i)
        transform.TransformPoint(points[i], points[i]);

    // The first sixteen bytes hold the integer BGRA channels.
    FEColor color;
    memcpy(&color, data, sizeof(color));
    EAGL::Colour colors[4];
    if (image->renderContext) {
        SFengColor tint;
        tint = color;
        tint *= contexts[image->renderContext].color;
        colors[1].packed = colors[2].packed = colors[3].packed = colors[0].packed =
            PackChannels((int)(tint.a * 255.0f), (int)(tint.r * 255.0f),
                         (int)(tint.g * 255.0f), (int)(tint.b * 255.0f));
    } else {
        colors[0].packed = colors[1].packed = colors[2].packed = colors[3].packed =
            PackChannels(color.a, color.r, color.g, color.b);
    }

    COORD2 uv[4];
    COORD2 corners[4];
    ((FengClearMemory)memset)(&corners[0], 0, sizeof(COORD2));
    corners[0].x = data->u0; corners[0].y = data->v0;
    ((FengClearMemory)memset)(&corners[1], 0, sizeof(COORD2));
    corners[1].x = data->u1; corners[1].y = data->v0;
    ((FengClearMemory)memset)(&corners[2], 0, sizeof(COORD2));
    corners[2].x = data->u1; corners[2].y = data->v1;
    ((FengClearMemory)memset)(&corners[3], 0, sizeof(COORD2));
    corners[3].x = data->u0; corners[3].y = data->v1;
    memcpy(uv, corners, sizeof(uv));
    sprite->DrawQuad(points, colors, uv);
}

void CFengInterface::RenderString(FEString *label) {
    char buffer[1024];
    label->text.Convert(buffer);
    FEObjData *data = (FEObjData *)label->data;
    COORD4 point;
    {
        COORD4 position;
        ((FengClearMemory)memset)(&position, 0, sizeof(position));
        position.x = data->position.x;
        position.y = data->position.y;
        position.w = 1.0f;
        point = position;
    }
    FEColor *color = (FEColor *)data;
    if (label->renderContext) {
        contexts[label->renderContext].transform.TransformPoint(point, point);
    }
    viewTransform.TransformPoint(point, point);

    CFont *font = (CFont *)label->resourceData;
    font->SetColor(CColor(color->r, color->g, color->b, color->a));
    if (CScreen::m_sVideoMode == 1) {
        font->SetScale(data->scale.x * 0.76f, data->scale.y * 1.15f);
    } else {
        font->SetScale(data->scale.x, data->scale.y);
    }
    // Reverse the two bits in each justification pair.
    unsigned long flags = label->unknown_68;
    unsigned int justify = 0;
    if (flags & 1) justify |= 2;
    if (flags & 2) justify |= 1;
    if (flags & 4) justify |= 8;
    if (flags & 8) justify |= 4;
    font->SetJustification(justify);
    font->DrawText(point.x, point.y, buffer);
}

void CFengInterface::DebugMessageQueued(unsigned long message, FEObject *from, FEPackage *, FEObject *to, unsigned long mask) {
    printf("FEng Queued msg %X, from %X to %X, mask is %X\n", message, from, to, mask);
}
void CFengInterface::DebugMessageProcessed(unsigned long message, FEObject *from, FEObject *to, FEPackage *, unsigned long mask) {
    printf("FEng Processed msg %X, from %X to %X, mask is %X\n", message, to, from, mask);
}

CFengInterface::~CFengInterface() {}

int CFengInterface::LocalizePackage(FEPackage *) { return 1; }
void CFengInterface::GetMouseInfo(FEMouseInfo &) {}
