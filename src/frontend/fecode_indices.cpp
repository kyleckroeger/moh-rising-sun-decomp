// AI-assisted reconstruction from GR8E69; see docs/research/feng-animation-lists.md.
#include "FEngElements.h"
#include "FEListIndex.h"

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
