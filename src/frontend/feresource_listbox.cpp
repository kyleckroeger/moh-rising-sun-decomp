// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#include "FEListBox.h"
#include "FEPackage.h"
// Inferred inline helpers.
static inline void SetResource(FECellResource &resource, long handle, long index, long data) {
    resource.handle = handle;
    resource.data = data;
    resource.index = index;
}
static inline void GetResource(const FEResourceRequest &request, void *&handle, void *&data) {
    handle = request.handle;
    data = request.data;
}
// Both setters clamp to the last column or row; an empty list box stays at zero.
static inline void SetCurrentColumn(FEListBox *list, unsigned long column) {
    list->currentColumn = list->numColumns ? (column < list->numColumns ? column : list->numColumns - 1) : 0;
}
static inline void SetCurrentRow(FEListBox *list, unsigned long row) {
    list->currentRow = list->numRows ? (row < list->numRows ? row : list->numRows - 1) : 0;
}
static inline FEListBoxCell &CurrentCell(FEListBox *list) {
    return list->cells[list->currentRow * list->numColumns + list->currentColumn];
}
void ResourceConnector::ConnectListBoxResources(FEListBox *list) {
    SetCurrentColumn(list, 0);
    SetCurrentRow(list, 0);
    unsigned long rows = list->numRows, columns = list->numColumns;
    for (unsigned long row = 0; row < rows; ++row) {
        for (unsigned long column = 0; column < columns; ++column) {
            long index = CurrentCell(list).resource.index;
            if (index != -1) {
                void *handle, *data;
                GetResource((*requests)[index], handle, data);
                SetResource(list->GetPCellData(list->currentColumn, list->currentRow)->resource,
                            (long)handle, index, (long)data);
            } else SetResource(list->GetPCellData(list->currentColumn, list->currentRow)->resource, 0, -1, 0);
            list->IncrementCellByColumn();
        }
    }
}
