// FECodeListBox: the list box whose cells the game fills through a callback.
// AI-assisted reconstruction from GR8E69; see docs/research/feng-animation-lists.md.
#include "FECodeListBox.h"
#include "FEString.h"
#include "FEngMemory.h"
#include "FEListIndex.h"
#include "ShellManager.h"

FECodeListBox::SelectCallback FECodeListBox::mpDefaultCallback = FECodeListBox::DefaultSelectCallback;

FECodeListBox::FECodeListBox() : game(0), numColumns(0), numRows(0), listFlags(2), totalColumns(0), totalRows(0), currentColumn(0), currentRow(0), targetColumn(0), targetRow(0), unknown_80(0.0f, 0.0f), cells(0), unknown_8c(0), unknown_90(0), stringsInUse(0), strings(0), stringBlock(0), blink(1.0f), blinkRate(-0.00138888892f), selectColor(0xffffffff), selectCallback(mpDefaultCallback), unknown_bc(0), unknown_c0(0) {
    type = 6;
}

FECodeListBox::FECodeListBox(const FECodeListBox &other, bool copyScripts)
    : FEObject(other, copyScripts), game(other.game), numColumns(0), numRows(0),
      listFlags(0), totalColumns(other.totalColumns), totalRows(other.totalRows),
      currentColumn(0), currentRow(0), targetColumn(0), targetRow(0),
      unknown_80(other.unknown_80), cells(0),
      unknown_8c(0), unknown_90(0), stringsInUse(0), strings(0), stringBlock(0),
      blink(1.0f), blinkRate(-0.00138888892f), selectColor(0xffffffff),
      selectCallback(other.selectCallback), unknown_bc(other.unknown_bc), unknown_c0(other.unknown_c0) {
    CopyProperties(other);
}

void FECodeListBox::CopyProperties(const FECodeListBox &other) {
    listFlags |= other.listFlags & 14;
    unknown_80 = other.unknown_80;
    totalColumns = other.totalColumns;
    totalRows = other.totalRows;
    Initialize(other.numColumns, other.numRows);
    if (stringBlock) { delete[] stringBlock; stringBlock = 0; }
    if (strings) { delete[] strings; strings = 0; }
    unknown_8c = 0;
    stringsInUse = 0;
    unknown_90 = 0;
    AllocateStrings(other.unknown_8c, other.unknown_90);
    unsigned long count = numColumns * numRows;
    for (unsigned long i = 0; i < count; ++i) {
        cells[i].resourceIndex = other.cells[i].resourceIndex;
        cells[i].type = other.cells[i].type;
        cells[i].unknown_4 = other.cells[i].unknown_4;
        cells[i].resource.handle = other.cells[i].resource.handle;
        cells[i].resource.index = other.cells[i].resource.index;
        cells[i].resource.data = other.cells[i].resource.data;
        cells[i].unknown_1c = other.cells[i].unknown_1c;
        if (cells[i].type == 2) {
            const short *source = other.cells[i].text;
            if (!source) return;
            cells[i].text = AllocateString();
            CopyString<short>(cells[i].text, source);
        }
        if (cells[i].type == 1) {
            cells[i].ImageRect() = other.cells[i].ImageRect();
        }
    }
}

FECodeListBox::~FECodeListBox() {
    if (cells) delete[] cells;
    if (stringBlock) delete[] stringBlock;
    if (strings) delete[] strings;
}

void FECodeListBox::Initialize(unsigned long newColumns, unsigned long newRows) {
    unsigned long oldColumns = numColumns, oldRows = numRows;
    FEListBoxCell *old = cells;
    numColumns = newColumns;
    numRows = newRows;
    cells = new ("source/FEngine/FECodeListBox.cpp:214") FEListBoxCell[newRows * newColumns];
    FEListBox::InitializeCell(cells, numRows * numColumns);
    SetTotalNumColumns(numColumns);
    SetTotalNumRows(numRows);
    if (listFlags & 1) {
        unsigned long keptColumns = numColumns < oldColumns ? numColumns : oldColumns;
        unsigned long keptRows = numRows < oldRows ? numRows : oldRows;
        if (old) {
            unsigned long row;
            for (row = 0; row < keptRows; ++row) {
                // The original copies the new row width here, even when growing.
                FECopyMemory(cells + row * numColumns, old + row * oldColumns, numColumns * sizeof(FEListBoxCell));
                for (unsigned long column = keptColumns; column < oldColumns; ++column) {
                    FEListBoxCell &cell = old[row * oldColumns + column];
                    if (cell.type == 2) DeallocateString(cell.text);
                }
            }
            for (row = keptRows; row < oldRows; ++row) {
                for (unsigned long column = 0; column < oldColumns; ++column) {
                    FEListBoxCell &cell = old[row * oldColumns + column];
                    if (cell.type == 2) DeallocateString(cell.text);
                }
            }
            delete[] old;
        }
    }
    listFlags |= 1;
}

FEObject *FECodeListBox::Clone(bool deep) { return new ("source/FEngine/FECodeListBox.cpp:278") FECodeListBox(*this, deep); }

void FECodeListBox::FillAllCells() {
    if (!totalColumns || !totalRows || !numRows || !numColumns) return;
    long row = currentRow, firstColumn = currentColumn;
    unsigned long rows = numRows;
    if (rows > totalRows) rows = totalRows;
    unsigned long columns = numColumns;
    if (columns > totalColumns) columns = totalColumns;
    typedef void (*FillCallback)(void *, FECodeListBox *, unsigned long, unsigned long);
    if (unknown_bc) {
        for (unsigned long y = 0; y < rows; ++y) {
            long column = firstColumn;
            for (unsigned long x = 0; x < columns; ++x) {
                ((FillCallback)unknown_bc)((void *)unknown_c0, this, column, row);
                column = FEWrapIndex(column + 1, totalColumns);
            }
            row = FEWrapIndex(row + 1, totalRows);
        }
    } else if (game) {
        for (unsigned long y = 0; y < rows; ++y) {
            long column = firstColumn;
            for (unsigned long x = 0; x < columns; ++x) {
                game->SetCellData(this, column, row);
                column = FEWrapIndex(column + 1, totalColumns);
            }
            row = FEWrapIndex(row + 1, totalRows);
        }
    }
}

void FECodeListBox::SetTotalNumColumns(unsigned long total) {
    totalColumns = total;
    currentColumn = CalculateCurrentFromTarget(targetColumn, total, numColumns);
}
void FECodeListBox::SetTotalNumRows(unsigned long total) {
    totalRows = total;
    currentRow = CalculateCurrentFromTarget(targetRow, total, numRows);
}

void FECodeListBox::AllocateStrings(unsigned long count, unsigned long length) {
    unsigned long row = 0, column;
    short *oldBlock = stringBlock;
    short **oldStrings = strings;
    unknown_8c = 0;
    stringsInUse = 0;
    unknown_90 = 0;
    stringBlock = 0;
    strings = 0;
    if (!count || !length) {
        // This empty walk is present in the target's zero-capacity path.
        for (row = 0; row < numRows; ++row)
            for (column = 0; column < numColumns; ++column) {}
    } else {
        unsigned long stride = length * sizeof(short);
        stringBlock = new ("source/FEngine/FECodeListBox.cpp:500") short[count * length];
        strings = new ("source/FEngine/FECodeListBox.cpp:504") short *[count];
        FEClearMemory(stringBlock, count * stride);
        for (row = 0; row < count; ++row) strings[row] = stringBlock + row * length;
        unknown_8c = count;
        unknown_90 = length;
        if (oldBlock && oldStrings) {
            for (row = 0; row < numRows; ++row) {
                for (column = 0; column < numColumns; ++column) {
                    FEListBoxCell &cell = cells[row * numColumns + column];
                    if (cell.type == 2) {
                        const short *source = cell.text;
                        cell.text = AllocateString();
                        CopyString<short>(cell.text, source, length);
                    }
                }
            }
        }
    }
    if (oldBlock) delete[] oldBlock;
    if (oldStrings) delete[] oldStrings;
}

void FECodeListBox::ScrollSelection(long column, long row) {
    ScrollSelection(column, currentColumn, targetColumn, totalColumns, numColumns, true);
    ScrollSelection(row, currentRow, targetRow, totalRows, numRows, false);
}

// Stand-in for a function the original linker dropped: the pool holds a 0.0 and the two integer conversion constants
// before Update's. What the function did is unknown.
float RemovedFunction(unsigned long a, long b, float scale) { return scale > 0.0f ? (float)a : (float)b; }

void FECodeListBox::Update(float dt) {
    if (selectCallback) selectCallback(this);
    float rate = blinkRate;
    float value = blink + rate * dt;
    blink = value;
    if (value < 0.0f) {
        blink = 0.0f;
        blinkRate = -rate;
    } else if (!(value <= 1.0f)) {
        blink = 1.0f;
        blinkRate = -rate;
    }
}

void FECodeListBox::DefaultSelectCallback(FECodeListBox *list) {
    FEColor &selected = list->selectColor;
    FEColor color(selected);
    color.a = (int)(list->blink * 255.0f);
    list->selectColor = color;
}

short *FECodeListBox::AllocateString() {
    short *text = strings[stringsInUse++];
    text[0] = 0;
    return text;
}
void FECodeListBox::DeallocateString(short *text) { strings[--stringsInUse] = text; }

long FECodeListBox::GetRealColumn(long column) const {
    long total = totalColumns, current = currentColumn, visible = numColumns;
    if (!total) return -1;
    if (column >= total) column %= total;
    long index = column - current;
    if (index < 0) index += total;
    index = FEWrapIndex(index, visible);
    return index;
}

long FECodeListBox::GetRealRow(long row) const {
    long total = totalRows, current = currentRow, visible = numRows;
    if (!total) return -1;
    if (row >= total) row %= total;
    long index = row - current;
    if (index < 0) index += total;
    index = FEWrapIndex(index, visible);
    return index;
}

int FECodeListBox::CheckMovement(long step, long current, long target, long total, long visible) {
    if ((listFlags & 4) && total <= visible) {
        game->NotificationMessage(FEHashUpper("CLB AT MIN"), this, 255, 0);
        game->NotificationMessage(FEHashUpper("CLB AT MAX"), this, 255, 0);
        return 0;
    }
    if (listFlags & 2) {
        if (listFlags & 4) {
            long position = current + step;
            if (position < 0) {
                game->NotificationMessage(FEHashUpper("CLB AT MIN"), this, 255, 0);
                return 0;
            }
            if (position >= total - visible) {
                game->NotificationMessage(FEHashUpper("CLB AT MAX"), this, 255, 0);
                return 0;
            }
        } else {
            long position = step + target;
            if (position < 0) {
                game->NotificationMessage(FEHashUpper("CLB AT MIN"), this, 255, 0);
                return 0;
            }
            if (position >= total) {
                game->NotificationMessage(FEHashUpper("CLB AT MAX"), this, 255, 0);
                return 0;
            }
        }
    }
    return 1;
}

int FECodeListBox::MakeMove(long step, unsigned long &current, unsigned long &target,
                           unsigned long total, unsigned long visible) {
    if (listFlags & 8) {
        current = FEWrapIndex(current + step, total);
        target = FEWrapIndex(target + step, total);
    } else if ((listFlags & 6) == 6) {
        current = FEWrapIndex(current + step, total);
        target = current;
    } else {
        unsigned long oldTarget = target;
        target = FEWrapIndex(target + step, total);
        if (step < 0) {
            if (current != oldTarget) return 0;
            current = target;
        } else {
            if (current == oldTarget) return 0;
            unsigned long distance = current < target ? target - current : target + total - current;
            if (distance < visible) return 0;
            current = FEWrapIndex(current + step, total);
        }
    }
    return 1;
}

typedef void (*FillCallback)(void *, FECodeListBox *, unsigned long, unsigned long);

int FECodeListBox::ScrollSelection(long step, unsigned long &current, unsigned long &target,
                                  unsigned long total, unsigned long visible, bool horizontal) {
    if (!step) return 0;
    if (!CheckMovement(step, current, target, total, visible)) return 0;
    if (!MakeMove(step, current, target, total, visible)) return 0;
    if (!total) return 1;
    if (horizontal) {
        if (step > 0) {
            unsigned long last = numColumns - 1;
            long column = FEWrapIndex(currentColumn + numColumns - 1, totalColumns);
        if (unknown_bc) {
            for (unsigned long row = 0; row < numRows; ++row) {
                short *recycled = cells[row * numColumns].text;
                unsigned long x;
                for (x = 0; x < last; ++x)
                    FECopyMemory(&cells[row * numColumns + x], &cells[row * numColumns + x + 1], sizeof(FEListBoxCell));
                cells[row * numColumns + x].text = recycled;
                ((FillCallback)unknown_bc)((void *)unknown_c0, this, column, FEWrapIndex(currentRow + row, totalRows));
            }
        } else if (game) {
            for (unsigned long row = 0; row < numRows; ++row) {
                short *recycled = cells[row * numColumns].text;
                unsigned long x;
                for (x = 0; x < last; ++x)
                    FECopyMemory(&cells[row * numColumns + x], &cells[row * numColumns + x + 1], sizeof(FEListBoxCell));
                cells[row * numColumns + x].text = recycled;
                game->SetCellData(this, column, FEWrapIndex(currentRow + row, totalRows));
            }
        }
        } else {
        if (unknown_bc) {
            for (unsigned long row = 0; row < numRows; ++row) {
                short *recycled = cells[numColumns + row * numColumns - 1].text;
                unsigned long x;
                for (x = numColumns - 1; x; --x)
                    FECopyMemory(&cells[row * numColumns + x], &cells[row * numColumns + x - 1], sizeof(FEListBoxCell));
                cells[row * numColumns + x].text = recycled;
                ((FillCallback)unknown_bc)((void *)unknown_c0, this, currentColumn, FEWrapIndex(currentRow + row, totalRows));
            }
        } else if (game) {
            for (unsigned long row = 0; row < numRows; ++row) {
                short *recycled = cells[numColumns + row * numColumns - 1].text;
                unsigned long x;
                for (x = numColumns - 1; x; --x)
                    FECopyMemory(&cells[row * numColumns + x], &cells[row * numColumns + x - 1], sizeof(FEListBoxCell));
                cells[row * numColumns + x].text = recycled;
                game->SetCellData(this, currentColumn, FEWrapIndex(currentRow + row, totalRows));
            }
        }
        }
    } else {
        if (step > 0) {
            unsigned long last = numRows - 1;
            long row = FEWrapIndex(currentRow + numRows - 1, totalRows);
        if (unknown_bc) {
            for (unsigned long column = 0; column < numColumns; ++column) {
                short *recycled = cells[column].text;
                unsigned long y;
                for (y = 0; y < last; ++y)
                    FECopyMemory(&cells[y * numColumns + column], &cells[y * numColumns + column + numColumns], sizeof(FEListBoxCell));
                cells[y * numColumns + column].text = recycled;
                ((FillCallback)unknown_bc)((void *)unknown_c0, this, FEWrapIndex(currentColumn + column, totalColumns), row);
            }
        } else if (game) {
            for (unsigned long column = 0; column < numColumns; ++column) {
                short *recycled = cells[column].text;
                unsigned long y;
                for (y = 0; y < last; ++y)
                    FECopyMemory(&cells[y * numColumns + column], &cells[y * numColumns + column + numColumns], sizeof(FEListBoxCell));
                cells[y * numColumns + column].text = recycled;
                game->SetCellData(this, FEWrapIndex(currentColumn + column, totalColumns), row);
            }
        }
        } else {
        if (unknown_bc) {
            for (unsigned long column = 0; column < numColumns; ++column) {
                unsigned long y = numRows - 1;
                short *recycled = cells[y * numColumns + column].text;
                for (; y; --y)
                    FECopyMemory(&cells[y * numColumns + column], &cells[y * numColumns + column - numColumns], sizeof(FEListBoxCell));
                cells[column].text = recycled;
                // Unlike the positive path, the original passes the same column each time.
                ((FillCallback)unknown_bc)((void *)unknown_c0, this, currentColumn, FEWrapIndex(currentRow + y, totalRows));
            }
        } else if (game) {
            for (unsigned long column = 0; column < numColumns; ++column) {
                unsigned long y = numRows - 1;
                short *recycled = cells[y * numColumns + column].text;
                for (; y; --y)
                    FECopyMemory(&cells[y * numColumns + column], &cells[y * numColumns + column - numColumns], sizeof(FEListBoxCell));
                cells[column].text = recycled;
                // Unlike the positive path, the original passes the same column each time.
                game->SetCellData(this, currentColumn, FEWrapIndex(currentRow + y, totalRows));
            }
        }
        }
    }
    return 1;
}

unsigned long FECodeListBox::CalculateCurrentFromTarget(unsigned long target, unsigned long total, unsigned long visible) {
    if (target >= total) target = total ? total - 1 : 0;
    unsigned long current = target;
    if (listFlags & 8) current = FEWrapIndex(current - (visible >> 1), total);
    return current;
}

void FECodeListBox::SetCellColor(unsigned long column, unsigned long row, unsigned long color, unsigned long columns, unsigned long rows) {
    unsigned long endRow = rows + row;
    unsigned long endColumn = columns + column;
    for (unsigned long y = row; y < endRow; y++) {
        for (unsigned long x = column; x < endColumn; x++) {
            long realColumn = GetRealColumn(x);
            FEListBoxCell *cell = &cells[GetRealRow(y) * numColumns + realColumn];
            cell->resourceIndex = color;
        }
    }
}
void FECodeListBox::SetCellScale(unsigned long column, unsigned long row, const FEPoint &scale, unsigned long columns, unsigned long rows) {
    unsigned long endRow = rows + row;
    unsigned long endColumn = columns + column;
    for (unsigned long y = row; y < endRow; y++) {
        for (unsigned long x = column; x < endColumn; x++) {
            long realColumn = GetRealColumn(x);
            FEListBoxCell *cell = &cells[GetRealRow(y) * numColumns + realColumn];
            cell->unknown_4.x = scale.x;
            cell->unknown_4.y = scale.y;
        }
    }
}
void FECodeListBox::SetCellJustification(unsigned long column, unsigned long row, unsigned long justify, unsigned long columns, unsigned long rows) {
    unsigned long endRow = rows + row;
    unsigned long endColumn = columns + column;
    for (unsigned long y = row; y < endRow; y++) {
        for (unsigned long x = column; x < endColumn; x++) {
            long realColumn = GetRealColumn(x);
            FEListBoxCell *cell = &cells[GetRealRow(y) * numColumns + realColumn];
            cell->unknown_1c = justify;
        }
    }
}
