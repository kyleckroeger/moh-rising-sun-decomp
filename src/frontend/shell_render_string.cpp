// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "FengImage.h"
#include "FEString.h"
#include "ShellManager.h"
#include "Screen.h"
#include "Color.h"

// Inferred inline helpers.
static inline int AtLeastZero(int value) { return value < 0 ? 0 : value; }
static inline int ClampChannel(int value) { return value > 255 ? 255 : AtLeastZero(value); }

void ShellManager::RenderString(FEString *label) {
    char buffer[1024];
    label->text.Convert(buffer);
    FEObjData *data = (FEObjData *)label->data;
    COORD4 point = {data->position.x, data->position.y, data->position.z, 1.0f};
    // The first sixteen bytes hold the integer BGRA channels.
    FEColor color;
    memcpy(&color, data, sizeof(color));
    if (label->renderContext) {
        contexts[label->renderContext].transform.TransformPoint(point, point);
        color.r = (int)(contexts[label->renderContext].color.r * color.r);
        color.g = (int)(contexts[label->renderContext].color.g * color.g);
        color.b = (int)(contexts[label->renderContext].color.b * color.b);
        color.a = (int)(contexts[label->renderContext].color.a * color.a);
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
