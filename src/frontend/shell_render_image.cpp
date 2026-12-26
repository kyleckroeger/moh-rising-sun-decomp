// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "FengImage.h"
#include "FEImage.h"
#include "ShellManager.h"

void ShellManager::RenderImage(FEImage *image) {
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
