// AI-assisted GR8E69 reconstruction. See docs/Loading.md.
#include "profile.h"
#include "Toilet.h"
#include <algorithm>

bool CRtcFile::GetRelocationTable(RelocationTable &table) const {
    if (!archive)
        return false;
    table.data = 0;
    table.unknown08 = 0;
    RelocationTable *first = archive->entries;
    RelocationTable *end = &archive->entries[archive->entryCount];
    RelocationTable *found = _STL::lower_bound(first, end, table);
    if (found != end && found->key == table.key) {
        table = *found;
        return true;
    }
    return false;
}
