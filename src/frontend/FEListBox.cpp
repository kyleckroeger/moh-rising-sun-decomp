// FEListBox: rows and columns of cells.
// See docs/research/feng-animation-lists.md.
#include "FEListBox.h"
#include "FEngMemory.h"
#include "FEngInterpolation.h"
#include <math.h>

// Stand-in for a function the original linker dropped: the pool holds these four names before the constructor's constants.
// What the function did with them is unknown.
const char *RemovedScrollName(int direction) {
    switch (direction) {
    case 0: return "Scroll Left";
    case 1: return "Scroll Right";
    case 2: return "Scroll Up";
    }
    return "Scroll Down";
}

FEListBox::FEListBox() : listFlags(4), numColumns(0), numRows(0), unknown_64(0.0f),
    unknown_68(0.0f), scrollX(0.0f), scrollY(0.0f), columns(0), rows(0),
    unknown_7c(1.0f), unknown_80(1.0f), currentColumn(0), currentRow(0), cells(0),
    targetX(0.0f), targetY(0.0f), unknown_98(0.0f), unknown_9c(0.0f),
    blink(1.0f), blinkRate(-0.00138888892f) {
    type = 4;
}

// Stand-ins for two functions the original linker dropped. The pool holds the label :118 with the constructor's three
// constants, then the labels :180, :192 and :204 with the 1.0 of new cells. FECodeListBox has a copy constructor and
// CopyProperties in the same place; that this class had them too is a guess.
void *RemovedCopyConstructor(FEListBox *box) {
    box->unknown_64 = 0.0f;
    box->blink = 1.0f;
    box->blinkRate = -0.00138888892f;
    return DWI_alloc("source/FEngine/FEListBox.cpp:118", sizeof(FEListBox), 256);
}
void RemovedCopyProperties(FEListBox *box, const FEListBox &other) {
    box->columns = new ("source/FEngine/FEListBox.cpp:180") FEListEntryData[other.numColumns];
    box->rows = new ("source/FEngine/FEListBox.cpp:192") FEListEntryData[other.numRows];
    box->cells = new ("source/FEngine/FEListBox.cpp:204") FEListBoxCell[other.numColumns * other.numRows];
}

FEListBox::~FEListBox() { Terminate(); }
void FEListBox::Terminate() {
    if (((listFlags ^ 1) & 1) == 0) {
        listFlags &= ~1;
        CleanupColumns();
        CleanupRows();
        CleanupCells();
    }
}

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

// Stand-ins for three functions the original linker dropped: the pool holds three more 0.0s before ScrollSelection's.
// What the functions did is unknown.
float RemovedFunction1() { return 0.0f; }
float RemovedFunction2() { return 0.0f; }
float RemovedFunction3() { return 0.0f; }

// Inferred inline helpers.
static inline void Assign(FEVector2 &out, const FEVector2 &in) { out.x = in.x; out.y = in.y; }
static inline FEVector2 Subtract(const FEVector2 &a, const FEVector2 &b) { return FEVector2(a.x - b.x, a.y - b.y); }
static inline float Length(const FEVector2 &v) { return sqrtf(v.x * v.x + v.y * v.y); }
static inline FEListEntryData &EntryAt(FEListEntryData *entries, long index) { return entries[index]; }

void FEListBox::ScrollSelection(long column, long row) {
    if ((listFlags & 0x60) == 0x60) return;
    if (listFlags & 0x20) column = 0;
    if (listFlags & 0x40) row = 0;
    if (!column && !row) return;
    if (column && !(listFlags & 0x20)) {
        long next = currentColumn + column;
        if (listFlags & 4) {
            if (next >= (long)numColumns) next = numColumns - 1;
            if (next < 0) next = 0;
            currentColumn = next;
            targetX = EntryAt(columns, next).cumulative;
        } else if (next < 0) {
            long at = numColumns + next;
            scrollX = targetX = EntryAt(columns, at).cumulative;
            do {
                scrollX += EntryAt(columns, at).size;
                at = (unsigned long)(at + 1) % numColumns;
            } while (at != currentColumn);
            listFlags |= 8;
            currentColumn = (unsigned long)next % numColumns;
        } else if (next >= (long)numColumns) {
            targetX = scrollX;
            long at = currentColumn;
            do {
                targetX += EntryAt(columns, (unsigned long)at % numColumns).size;
                ++at;
            } while (at != next);
            listFlags |= 8;
            currentColumn = (unsigned long)next % numColumns;
        } else {
            currentColumn = next;
            targetX = EntryAt(columns, next).cumulative;
        }
        float remaining = 0.0f;
        for (unsigned long i = currentColumn; i < numColumns; ++i) remaining += EntryAt(columns, i).size;
        if (listFlags & 4) {
            if (!(remaining >= unknown_64)) targetX -= unknown_64 - remaining;
        } else if (!(remaining >= unknown_64)) listFlags |= 8;
        listFlags |= 32;
    }
    if (row && !(listFlags & 0x40)) {
        long next = currentRow + row;
        if (listFlags & 4) {
            if (next >= (long)numRows) next = numRows - 1;
            if (next < 0) next = 0;
            currentRow = next;
            targetY = EntryAt(rows, next).cumulative;
        } else if (next < 0) {
            long at = numRows + next;
            scrollY = targetY = EntryAt(rows, at).cumulative;
            do {
                scrollY += EntryAt(rows, at).size;
                at = (unsigned long)(at + 1) % numRows;
            } while (at != currentRow);
            listFlags |= 8;
            currentRow = (unsigned long)next % numRows;
        } else if (next >= (long)numRows) {
            targetY = scrollY;
            long at = currentRow;
            do {
                targetY += EntryAt(rows, (unsigned long)at % numRows).size;
                ++at;
            } while (at != next);
            listFlags |= 8;
            currentRow = (unsigned long)next % numRows;
        } else {
            currentRow = next;
            targetY = EntryAt(rows, next).cumulative;
        }
        float remaining = 0.0f;
        for (unsigned long i = currentRow; i < numRows; ++i) remaining += EntryAt(rows, i).size;
        if (listFlags & 4) {
            if (!(remaining >= unknown_68)) targetY -= unknown_68 - remaining;
        } else if (!(remaining >= unknown_68)) listFlags |= 16;
        listFlags |= 64;
    }
    listFlags |= 2;
    FEVector2 &target = *(FEVector2 *)&targetX;
    FEVector2 &scroll = *(FEVector2 *)&scrollX;
    FEVector2 &direction = *(FEVector2 *)&unknown_98;
    Assign(direction, Subtract(target, scroll));
    if (!(Length(direction) >= 0.1f)) {
        CompleteScroll();
    } else {
        direction *= 1.0f / Length(direction);
    }
}

void FEListBox::Update(float dt) {
    blink += blinkRate * dt;
    if (blink < 0.0f) {
        blink = 0.0f;
        blinkRate = -blinkRate;
    } else if (!(blink <= 1.0f)) {
        blink = 1.0f;
        blinkRate = -blinkRate;
    }
    if (listFlags & 2) {
        FEVector2 direction(*(FEVector2 *)&unknown_98);
        FEVector2 &size = *(FEVector2 *)&unknown_7c;
        FEVector2 &scroll = *(FEVector2 *)&scrollX;
        FEVector2 &target = *(FEVector2 *)&targetX;
        FEVector2 step(direction);
        step *= (float)fabs(direction.Dot(size)) * dt;
        scroll += step;
        if (!(direction.Dot(target) - direction.Dot(scroll) >= 0.0f)) CompleteScroll();
    }
}

void FEListBox::SetAutoWrap(bool wrap) {
    if (wrap) listFlags &= ~4;
    else listFlags |= 4;
}
void FEListBox::InitializeListEntry(FEListEntryData *entry, unsigned long count) {
    void *data = entry;
    memset(data, 0, count * sizeof(FEListEntryData));
}

void FEListBox::InitializeCell(FEListBoxCell *cells, unsigned long count) {
    for (unsigned long i = 0; i < count; ++i) {
        FEListBoxCell &cell = cells[i];
        cell.resourceIndex = -1;
        cell.unknown_4 = FEPoint(1.0f, 1.0f);
        cell.resource.handle = 0;
        cell.resource.data = 0;
        cell.resource.index = 0;
        cell.type = 0;
        FECellImageRect &rect = cell.ImageRect();
        rect.left = 0.0f;
        rect.top = 0.0f;
        rect.right = 1.0f;
        rect.bottom = 1.0f;
        cell.unknown_1c = 0;
    }
}

void FEListBox::CleanupColumns() {
    if (numColumns) {
        if (columns) delete[] columns;
        columns = 0;
        numColumns = 0;
    }
}
void FEListBox::CleanupRows() {
    if (numRows) {
        if (rows) delete[] rows;
        rows = 0;
        numRows = 0;
    }
}
void FEListBox::CleanupCells() {
    unsigned long count = numRows * numColumns;
    if (count) {
        for (unsigned long i = 0; i < count; i++) {
            if (cells[i].type == 2 && cells[i].text) {
                delete[] cells[i].text;
                cells[i].text = 0;
            }
        }
        if (cells) delete[] cells;
        cells = 0;
    }
}
void FEListBox::RecalculateCummulative() {
    FEListEntryData *entry = columns;
    float total = 0.0f;
    for (unsigned long i = 0; i < numColumns; i++) {
        entry->cumulative = total;
        total += entry->size;
        entry++;
    }
    entry = rows;
    total = 0.0f;
    for (unsigned long i = 0; i < numRows; i++) {
        entry->cumulative = total;
        total += entry->size;
        entry++;
    }
}
void FEListBox::CompleteScroll() {
    listFlags &= ~98;
    scrollX = targetX;
    scrollY = targetY;
    if (currentColumn == 0) {
        listFlags &= ~8;
        scrollX = 0.0f;
    }
    if (currentRow == 0) {
        listFlags &= ~16;
        scrollY = 0.0f;
    }
}
FEListBoxCell *FEListBox::GetPCellData(unsigned long column, unsigned long row) {
    return &cells[row * numColumns + column];
}
