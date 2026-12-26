// Scoped dListBox.cpp storage reused from the accepted ListBox fragments.
#ifndef GAME_SHELL_LIST_BOX_H
#define GAME_SHELL_LIST_BOX_H
#include "profile.h"
#include <vector>
#include <string.h>
class FEngine;
#ifdef GAME_WHOLE_FILE
static char s_xsNull[] = ""; // Each file that includes this header has its own.
#else
extern char s_xsNull[];
#endif
class ListBox {
  public:
    class Row {
      public:
        Row(int count, long rowId) {
            id = rowId;
            fieldCount = count;
            fields = new char *[count];
            for (int i = 0; i < fieldCount; ++i) {
                fields[i] = new char[17];
                fields[i][0] = 0;
            }
            unknown08 = -1;
        }
        ~Row();
        void SetField(int index, const char *value) {
            if (index < fieldCount) strncpy(fields[index], value, 17);
        }
        const char *Field(int index) const { return index < fieldCount ? fields[index] : s_xsNull; }
        int IsVisible(unsigned char field) const {
            if (field < fieldCount) return (unknown08 & (1 << field)) > 0;
            return 0;
        }
        char **fields;    // +0x00
        int fieldCount;   // +0x04
        int unknown08;    // +0x08, visibility mask, initialized to -1.
        long id;          // +0x0c
    };
    ListBox(FEngine *);
    ~ListBox();
    void Clear();
    int AddRow(Row *);
    void RemoveRow(Row *);
    void ScrollUp();
    void ScrollDown();
    Row *GetSelectedRow();
    void SetSelectedRowById(long);
    Row *GetRowByIndex(long);
    int GetRowIndexById(long);
    int GetNumRows();
    int GetNumScreenRows();
    void SelectVisible(int index) {
        // The clamp queries both counts again when the requested row is beyond the last.
        selected = index > (GetNumRows() < GetNumScreenRows() ? GetNumRows() - 1 : GetNumScreenRows() - 1)
            ? (GetNumRows() < GetNumScreenRows() ? GetNumRows() - 1 : GetNumScreenRows() - 1)
            : index;
    }
    int GetRowFieldWidth(unsigned char);
    int CountRows();
    void SetRowScript(long, unsigned long);
    void Update();
    Row *RowAt(long index) {
        if (index < 0 || index >= (int)order.size())
            return 0;
        int row = order[index];
        if (row < 0 || row >= (int)rows.size())
            return 0;
        return rows[row];
    }
    char prefix[16];         // +0x00
    int screenRows;          // +0x10; counted on demand when not positive.
    int top;                 // +0x14
    int selected;            // +0x18; relative to top.
    int fieldWidths[32];     // +0x1c; negative until counted.
    FEngine *engine;         // +0x9c
    unsigned char unknowna0[4];
    _STL::vector<Row *> rows;  // +0xa4
    _STL::vector<int> order;   // +0xb4; indices into rows, in display order.
};

#endif
