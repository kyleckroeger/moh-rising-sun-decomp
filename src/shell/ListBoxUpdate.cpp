// AI-assisted GR8E69 reconstruction. See docs/research/frontend-online-menus.md.
#include "ListBoxDisplay.h"

struct RowScripts { char hide[8], highlight[12], idle[8]; };
static const RowScripts styles __attribute__((section(".rodata.styles"))) = {
    "Hide", "Highlight", "Idle"
};

// The two helpers are inferred: one cuts the text and appends dots, the other fills a string object.
static inline void Shorten(char *out, const char *text, int length) {
    strncpy(out, text, length);
    out[length] = 0;
    strcat(out, dots.name);
}

static inline void SetString(FEStringObject *object, const char *text) { object->text = text; }

void ListBox::Update() {
    char label[128];
    for (int row = 0; row < GetNumScreenRows(); ++row) {
        Row *item = 0;
        long index = row + top;
        if (index >= 0 && index < (int)order.size()) {
            long id = order[index];
            if (id >= 0 && id < (int)rows.size()) item = rows[id];
        }
        if (!item) SetRowScript(row, FEHashUpper(styles.hide));
        else if (row == selected) SetRowScript(row, FEHashUpper(styles.highlight));
        else SetRowScript(row, FEHashUpper(styles.idle));
        if (!item) continue;
        for (int i = 0; i < item->fieldCount; ++i) {
            sprintf(label, fieldName.name, prefix, row, i);
            FEObject *object = engine->FindObject(label, 0);
            if (!object) continue;
            if (!item->IsVisible(i)) {
                FEScript *script = object->FindScript(FEHashUpper(styles.hide));
                if (script && object->currentScript != script) object->SetScript(script, false);
            } else if (object->type == 2) {
                const char *value = item->Field((unsigned char)i);
                char text[128];
                strcpy(text, value);
                int fieldWidth = GetRowFieldWidth(i);
                CFont *font = (CFont *)object->resourceData;
                int length = strlen(value);
                float width, height;
                font->GetRenderedSize(value, width, height);
                float available;
                if (!(width <= fieldWidth)) {
                    do {
                        char *buffer = text;
                        --length;
                        available = fieldWidth;
                        Shorten(buffer, value, length);
                        font->GetRenderedSize(buffer, width, height);
                    } while (width > available);
                }
                SetString((FEStringObject *)object, text);
                object->flags |= 0x00400000;
            }
        }
    }
}
