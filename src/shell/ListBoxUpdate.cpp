// AI-assisted GR8E69 reconstruction. See docs/research/frontend-online-menus.md.
#ifdef DECOMP_COMPARE
#include "ListBoxDisplay.h"

struct RowScripts { char hide[8], highlight[12], idle[8]; };
static const RowScripts styles __attribute__((section(".rodata.styles"))) = {
    "Hide", "Highlight", "Idle"
};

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
                int limit = GetRowFieldWidth(i);
                FEWideString &display = ((FEStringObject *)object)->text;
                CFont *font = (CFont *)object->resourceData;
                int length = strlen(value);
                float width, height;
                font->GetRenderedSize(value, width, height);
                while (width > limit) {
                    --length;
                    strncpy(text, value, length);
                    text[length] = 0;
                    strcat(text, dots.name);
                    font->GetRenderedSize(text, width, height);
                }
                display = text;
                object->flags |= 0x00400000;
            }
        }
    }
}
#endif
