// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#include "FEPackageReader.h"
#include "FEngElements.h"
// Inferred helper: keeps a column or row inside the list.
static inline unsigned long InsideList(unsigned long index, unsigned long count) {
    return count ? (index < count ? index : count - 1) : 0;
}
// Inferred helper: a tag word holding a float.
static inline float FETagFloat(FETag *tag, int index) {
    unsigned long bits = FETagLong(tag, index);
    return *(float *)&bits;
}
// Inferred helper.
static inline void SetCurrentCellRect(FEListBox *list, const FECellImageRect &rect) {
    list->GetPCellData(list->currentColumn, list->currentRow)->ImageRect() = rect;
}
void FEPackageReader::ProcessListBoxTag(FETag *tag) {
    FEListBox *list = (FEListBox *)object;
    switch (FESwapShort(tag->id)) {
    case 0x644c: {
        unsigned long *data = (unsigned long *)(tag + 1);
        list->SetNumColumns(FESwap(data[0]));
        list->SetNumRows(FESwap(data[1]));
        columnIndex = rowIndex = cellIndex = -1;
        list->currentColumn = InsideList(0, list->numColumns);
        list->currentRow = InsideList(0, list->numRows);
        break;
    }
    case 0x774c: list->SetAutoWrap(FETagLong(tag, 0) != 0); break;
    case 0x764c: {
        FEPoint size(FETagFloat(tag, 0), FETagFloat(tag, 1));
        *(FEPoint *)&list->unknown_64 = size;
        break;
    }
    case 0x734c: {
        FEPoint size(FETagFloat(tag, 0), FETagFloat(tag, 1));
        *(FEPoint *)&list->unknown_7c = size;
        break;
    }
    case 0x634c: {
        ++columnIndex;
        FEListEntryData &entry = list->columns[columnIndex];
        entry.size = FETagFloat(tag, 0);
        entry.unknown_8 = FETagLong(tag, 1);
        break;
    }
    case 0x724c: {
        ++rowIndex;
        FEListEntryData &entry = list->rows[rowIndex];
        entry.size = FETagFloat(tag, 0);
        entry.unknown_8 = FETagLong(tag, 1);
        break;
    }
    case 0x6343: {
        ++cellIndex;
        if (cellIndex) list->IncrementCellByColumn();
        const FEColor &color = FEColor(FETagLong(tag, 0));
        list->GetPCellData(list->currentColumn, list->currentRow)->resourceIndex = (unsigned long)color;
        break;
    }
    case 0x7343: {
        FEPoint scale(FETagFloat(tag, 0), FETagFloat(tag, 1));
        list->GetPCellData(list->currentColumn, list->currentRow)->unknown_4 = scale;
        break;
    }
    case 0x7243: {
        long handle = 0, data = 0;
        unsigned long index = FETagLong(tag, 0);
        FECellResource &resource = list->GetPCellData(list->currentColumn, list->currentRow)->resource;
        resource.handle = handle;
        resource.data = data;
        resource.index = index;
        break;
    }
    case 0x5443: list->SetCellType(FETagLong(tag, 0)); break;
    case 0x7443: list->SetCellString((const short *)(tag + 1)); break;
    case 0x6943: {
        FECellImageRect rect;
        rect.left = FETagFloat(tag, 0);
        rect.top = FETagFloat(tag, 1);
        rect.right = FETagFloat(tag, 2);
        rect.bottom = FETagFloat(tag, 3);
        SetCurrentCellRect(list, rect);
        break;
    }
    }
}
void FEPackageReader::ProcessCodeListBoxTag(FETag *tag) {
    FECodeListBox *list = (FECodeListBox *)object;
    switch (FESwapShort(tag->id)) {
    case 0x444c: list->Initialize(FETagLong(tag, 0), FETagLong(tag, 1)); break;
    case 0x764c: {
        FEPoint size(FETagFloat(tag, 0), FETagFloat(tag, 1));
        list->unknown_80 = size;
        break;
    }
    case 0x4953: list->AllocateStrings(FETagLong(tag, 0), FETagLong(tag, 1)); break;
    case 0x744c:
        list->listFlags &= 1;
        list->listFlags |= FETagLong(tag, 0) & ~1;
        break;
    case 0x6a4c: list->SetCellJustification(0, 0, FETagLong(tag, 0), list->numColumns, list->numRows); break;
    case 0x6343: list->SetCellColor(0, 0, FETagLong(tag, 0), list->numColumns, list->numRows); break;
    case 0x7343: {
        FEPoint scale(FETagFloat(tag, 0), FETagFloat(tag, 1));
        list->SetCellScale(0, 0, scale, list->numColumns, list->numRows);
        break;
    }
    }
}
