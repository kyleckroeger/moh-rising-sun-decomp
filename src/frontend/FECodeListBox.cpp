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
