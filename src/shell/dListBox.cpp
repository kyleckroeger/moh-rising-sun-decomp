// dListBox.cpp: the shell's list of text rows, shown through FEng strings named by row and field. Names come from the
// symbol table; member names are inferred from this code. See docs/research/frontend-online-menus.md.
#include "FEString.h"
#include "FEGroup.h"
#include "FEImage.h"
#include "profile.h"
#include <map>
#include "FESimpleImage.h"
#include <vector>
#include <string.h>
#include <stdio.h>
#include "ShellListBox.h"
#include "FEngine.h"
#include "FEScript.h"
#include "ShellManager.h"
#include "Font.h"

static const char s_DefaultPrefix[] = "LISTBOX_";

ListBox::ListBox(FEngine *feng) {
    engine = feng;
    screenRows = 0;
    strncpy(prefix, s_DefaultPrefix, 16);
    for (int i = 31; i >= 0; i--)
        fieldWidths[i] = -1;
    Clear();
}

ListBox::~ListBox() { Clear(); }

// Inferred helper.
static inline void SetString(FEString *object, const char *text) { object->text = text; }

void ListBox::Update() {
    char label[128];
    for (int row = 0; row < GetNumScreenRows(); ++row) {
        Row *item = 0;
        long index = row + top;
        if (index >= 0 && index < (int)order.size()) {
            long id = order[index];
            if (id >= 0 && id < (int)rows.size()) item = rows[id];
        }
        if (!item) SetRowScript(row, FEHashUpper("Hide"));
        else if (row == selected) SetRowScript(row, FEHashUpper("Highlight"));
        else SetRowScript(row, FEHashUpper("Idle"));
        if (!item) continue;
        for (int i = 0; i < item->fieldCount; ++i) {
            sprintf(label, "%sFIELD_%d_%d", prefix, row, i);
            FEObject *object = engine->FindObject(label, 0);
            if (!object) continue;
            if (!item->IsVisible(i)) {
                FEScript *script = object->FindScript(FEHashUpper("Hide"));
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
                        strncpy(buffer, value, length);
                        buffer[length] = 0;
                        strcat(buffer, "...");
                        font->GetRenderedSize(buffer, width, height);
                    } while (width > available);
                }
                SetString((FEString *)object, text);
                object->flags |= 0x00400000;
            }
        }
    }
}

void ListBox::Clear() {
    for (int i = 0; i < (int)rows.size(); i++) {
        delete rows[i];
        rows[i] = 0;
    }
    rows.clear();
    order.clear();
    top = 0;
    selected = 0;
}

void ListBox::ScrollUp() {
    selected--;
    if (selected < 0) {
        selected = 0;
        if (top > 0)
            top--;
    } else
        g_Shell.PlayShellSound((EShellSoundType)10);
}

void ListBox::ScrollDown() {
    if (selected + top < (int)order.size() - 1) {
        selected++;
        if (selected >= GetNumScreenRows()) {
            selected = GetNumScreenRows() - 1;
            if (top < (int)order.size() - 1)
                top++;
        } else
            g_Shell.PlayShellSound((EShellSoundType)10);
    }
}

ListBox::Row *ListBox::GetSelectedRow() { return RowAt(selected + top); }

void ListBox::SetSelectedRowById(long id) {
    selected = GetRowIndexById(id) - top;
    if (selected < 0 || selected >= GetNumScreenRows())
        selected = -1;
}

int ListBox::AddRow(Row *row) {
    for (Row **it = rows.begin(); it != rows.end(); it++) {
        if (strcmp(row->Field(0), (*it)->Field(0)) == 0) {
            delete row;
            return 0;
        }
    }
    rows.push_back(row);
    order.push_back(rows.size() - 1);
    return 1;
}

void ListBox::RemoveRow(Row *row) {
    if (row) {
        int rowIndex = 0;
        while (rowIndex < (int)rows.size() && rows[rowIndex] != row)
            rowIndex++;
        int orderIndex = 0;
        while (orderIndex < (int)order.size() && order[orderIndex] != rowIndex)
            orderIndex++;
        rows.erase(&rows[rowIndex]);
        int *orderEntry = order.begin();
        orderEntry += orderIndex;
        order.erase(orderEntry);
        for (int i = 0; i < (int)order.size(); i++) {
            if (order[i] > rowIndex)
                order[i]--;
        }
        if (selected + top >= (int)rows.size())
            ScrollUp();
    }
}

ListBox::Row *ListBox::GetRowByIndex(long index) { return RowAt(index); }

int ListBox::GetRowIndexById(long id) {
    for (int i = 0; i < (int)order.size(); i++) {
        if (rows[order[i]]->id == id)
            return i;
    }
    return -1;
}

int ListBox::GetNumRows() { return rows.size(); }

int ListBox::GetNumScreenRows() {
    if (screenRows <= 0)
        screenRows = CountRows();
    return screenRows;
}

int ListBox::GetRowFieldWidth(unsigned char field) {
    if (fieldWidths[field] < 0)
        CountRows();
    return fieldWidths[field];
}

static inline void ApplyRowScript(FEObject *object, unsigned long hash) {
    if (object) {
        FEScript *script = object->FindScript(hash);
        if (script && object->currentScript != script) object->SetScript(script, false);
    }
}

void ListBox::SetRowScript(long row, unsigned long hash) {
    char label[128];
    sprintf(label, "%sROW_%d", prefix, row);
    ApplyRowScript(engine->FindObject(FEHashUpper(label), 0), hash);
    for (int i = 0; i < 32; ++i) {
        sprintf(label, "%sFIELD_%d_%d", prefix, row, i);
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
                sprintf(field, "%sFIELD_%d_%d", prefix, 0, i);
                FEObject *object = engine->FindObject(FEHashUpper(field), 0);
                if (!object) {
                    fieldWidths[i] = 0;
                } else if (object->type == 2) {
                    ((FEString *)object)->text.Convert(text);
                    CFont *font = (CFont *)object->resourceData;
                    float width, height, marker;
                    font->GetRenderedSize(text, width, height);
                    font->GetRenderedSize("...", marker, height);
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

ListBox::Row::~Row() {
    for (int i = 0; i < fieldCount; i++) {
        delete[] fields[i];
        fields[i] = 0;
    }
    if (fieldCount > 0)
        delete[] fields;
}
