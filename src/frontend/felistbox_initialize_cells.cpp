// AI-assisted reconstruction from GR8E69; see docs/research/feng-animation-lists.md.
#include "FEListBox.h"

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
