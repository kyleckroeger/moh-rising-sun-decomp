// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "FengImage.h"
#include "Screen.h"
#include "Color.h"

#if defined(DECOMP_COMPARE)
static inline unsigned char ClampChannel(int value) {
    return value > 255 ? 255 : value < 0 ? 0 : value;
}

void ShellManager::RenderString(FEString *label) {
    char buffer[1024];
    label->text.Convert(buffer);
    FEObjData *data = (FEObjData *)label->data;
    COORD4 point;
    {
        COORD4 position;
        ((FengClearMemory)memset)(&position, 0, sizeof(position));
        position.x = data->position.x;
        position.y = data->position.y;
        position.z = data->position.z;
        position.w = 1.0f;
        point = position;
    }
    // The first sixteen bytes hold the integer BGRA channels.
    FEColor color;
    memcpy(&color, data, sizeof(color));
    if (label->renderContext) {
        contexts[label->renderContext].transform.TransformPoint(point, point);
        const SFengRenderContext &context = contexts[label->renderContext];
        float r = color.r;
        float g = color.g;
        float b = color.b;
        float a = color.a;
        color.r = (int)(context.color.r * r);
        color.g = (int)(context.color.g * g);
        color.b = (int)(context.color.b * b);
        color.a = (int)(context.color.a * a);
    }
    viewTransform.TransformPoint(point, point);

    CFont *font = (CFont *)label->resourceData;
    font->SetColor(CColor(ClampChannel(color.r), ClampChannel(color.g),
                         ClampChannel(color.b), ClampChannel(color.a)));
    if (CScreen::m_sVideoMode == 1) {
        if (!label->resourceHandle)
            font->SetScale(data->scale.x * 0.76f, data->scale.y * 1.15f);
        else
            font->SetScale(data->scale.x, data->scale.y * 1.15f);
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
#endif
