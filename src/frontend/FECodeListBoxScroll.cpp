// FECodeListBox.cpp's update, movement and cell properties. Constants of code the original linker dropped lie between
// this part's and the first part's, so the file stays in two parts; see FECodeListBox.cpp.
#include "FECodeListBox.h"
#include "FEString.h"
#include "FEngMemory.h"
#include "FEListIndex.h"
#include "ShellManager.h"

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
