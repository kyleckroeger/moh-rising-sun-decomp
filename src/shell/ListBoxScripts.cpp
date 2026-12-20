// AI-assisted GR8E69 reconstruction. See docs/research/frontend-online-menus.md.
#include "ListBoxDisplay.h"

void ListBox::SetRowScript(long row, unsigned long hash) {
    char label[128];
    sprintf(label, "%sROW_%d", prefix, row);
    ApplyRowScript(engine->FindObject(FEHashUpper(label), 0), hash);
    for (int i = 0; i < 32; ++i) {
        sprintf(label, fieldName.name, prefix, row, i);
        ApplyRowScript(engine->FindObject(FEHashUpper(label), 0), hash);
    }
}

int ListBox::CountRows() {
    char text[128];
    char label[64];
    int row = 0;
    sprintf(label, "%sFIELD_%d_0", prefix, row);
    while (engine->FindObject(FEHashUpper(label), 0)) {
        for (int i = 0; i < 32; ++i) {
            if (fieldWidths[i] == -1) {
                char field[64];
                sprintf(field, fieldName.name, prefix, 0, i);
                FEObject *object = engine->FindObject(FEHashUpper(field), 0);
                if (!object) {
                    fieldWidths[i] = 0;
                } else if (object->type == 2) {
                    ((FEStringObject *)object)->text.Convert(text);
                    CFont *font = (CFont *)object->resourceData;
                    float width, height, marker;
                    font->GetRenderedSize(text, width, height);
                    font->GetRenderedSize(dots.name, marker, height);
                    fieldWidths[i] = width;
                    // The retail build formats this message without testing the result.
                    char message[64];
                    sprintf(message, "Column %d is too narrow.", i);
                }
            }
        }
        sprintf(label, "%sFIELD_%d_0", prefix, ++row);
    }
    return row;
}
