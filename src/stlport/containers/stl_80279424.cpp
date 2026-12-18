// AI-assisted integration from GR8E69. See docs/GameContainers.md.
// STLport templates retain their upstream notices.
#include "profile.h"
#include <algorithm>

struct RelocationTable {
    int key;
    unsigned char unknown_04[8];

    bool operator<(const RelocationTable &other) const { return key < other.key; }
};

namespace _STL {
template RelocationTable *__lower_bound<RelocationTable *, RelocationTable, less<RelocationTable>, int>(
    RelocationTable *, RelocationTable *,
    const RelocationTable &, less<RelocationTable>, int *);
} // namespace _STL
