// FEListBox.cpp's sizes and cell contents: its second part. Strings and constants of code the original linker dropped
// lie between the parts' own, so the file stays in three; see FEListBox.cpp and FEListBoxScroll.cpp.
#include "FEListBox.h"
#include "FEngMemory.h"

void FEListBox::SetNumColumns(unsigned long count) {
    if (!count) { CleanupColumns(); CleanupCells(); return; }
    FEListEntryData *entries = new ("source/FEngine/FEListBox.cpp:263") FEListEntryData[count];
    unsigned long keep = 0;
    if (numColumns) {
        keep = numColumns < count ? numColumns : count;
        FECopyMemory(entries, columns, keep * sizeof(FEListEntryData));
        if (columns) delete[] columns;
    }
    InitializeListEntry(entries + keep, count - keep);
    FEListBoxCell *replacement = 0;
    unsigned long total = count * numRows;
    if (total) {
        replacement = new ("source/FEngine/FEListBox.cpp:287") FEListBoxCell[total];
        if (cells) {
            for (unsigned long row = 0; row < numRows; ++row) {
                // This is a byte count in the original, not keep * sizeof(cell).
                FECopyMemory(replacement + row * count, cells + row * numColumns, keep);
                InitializeCell(replacement + row * count + keep, count - keep);
            }
            if (cells) delete[] cells;
        } else InitializeCell(replacement, total);
    }
    numColumns = count;
    columns = entries;
    cells = replacement;
}

void FEListBox::SetNumRows(unsigned long count) {
    if (!count) { CleanupRows(); CleanupCells(); return; }
    FEListEntryData *entries = new ("source/FEngine/FEListBox.cpp:339") FEListEntryData[count];
    unsigned long keep = 0;
    if (numRows) {
        keep = numRows < count ? numRows : count;
        FECopyMemory(entries, rows, keep * sizeof(FEListEntryData));
        if (rows) delete[] rows;
    }
    InitializeListEntry(entries + keep, count - keep);
    FEListBoxCell *replacement = 0;
    unsigned long total = numColumns * count;
    if (total) {
        replacement = new ("source/FEngine/FEListBox.cpp:363") FEListBoxCell[total];
        if (cells) {
            // Preserve the original byte-count behavior, including partial cells.
            FECopyMemory(replacement, cells, keep * numColumns);
            InitializeCell(replacement + keep * numColumns, (count - keep) * numColumns);
            if (cells) delete[] cells;
        } else InitializeCell(replacement, total);
    }
    numRows = count;
    rows = entries;
    cells = replacement;
}

void FEListBox::SetCellType(unsigned long type) {
    FEListBoxCell *cell = &cells[currentRow * numColumns + currentColumn];
    if (cell->type != type) {
        if (cell->type == 2 && cell->text) {
            delete[] cell->text;
            cell->text = 0;
        }
        cell->type = type;
    }
}
void FEListBox::SetCellString(const short *text) {
    FEListBoxCell *cell = &cells[currentRow * numColumns + currentColumn];
    if (cell->text) {
        delete[] cell->text;
        cell->text = 0;
    }
    if (text) {
        long size = (GetStringLength(text) + 1) * 2;
        void *copy = DWI_alloc("source/FEngine/FEListBox.cpp:528", size, 256);
        cell->text = (short *)copy;
        memcpy(copy, (const void *)text, size);
    }
}
void FEListBox::IncrementCellByColumn() {
    if (++currentColumn >= numColumns) {
        currentColumn = 0;
        if (++currentRow >= numRows) currentRow = 0;
    }
}
