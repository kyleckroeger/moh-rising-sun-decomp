// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#include "CompartmentGeometry.h"

static int _GetGeomRangeEnd(const PrimerTable &table, int start) {
    int found = -1;
    for (int i = 0; i < table.count; ++i) {
        if (table.ranges[i].start == start) {
            found = i;
            break;
        }
    }
    return found == table.count - 1 ? table.end : table.ranges[found + 1].start;
}
