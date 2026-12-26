// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "FengImage.h"
#include "FEString.h"
#include "Screen.h"
#include "Color.h"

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
