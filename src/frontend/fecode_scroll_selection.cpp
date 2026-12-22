// AI-assisted reconstruction from GR8E69; see docs/research/feng-animation-lists.md.
#include "FEngElements.h"
#include "FEListIndex.h"
#include "ShellManager.h"
#include "FEngMemory.h"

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
