// AI-assisted integration from GR8E69. See docs/GameContainers.md.
// STLport templates retain their upstream notices.
#include "profile.h"
#include <list>
#include <algorithm>

class TriggerObject;
struct AStarVolume {
    unsigned char network;
    TriggerObject *trigger;

    bool operator==(const AStarVolume &other) const {
        return network == other.network && trigger == other.trigger;
    }
};

namespace _STL {
template void _List_base<AStarVolume, allocator<AStarVolume> >::clear();

typedef list<AStarVolume>::iterator VolumeIterator;
template VolumeIterator find<VolumeIterator, AStarVolume>(VolumeIterator, VolumeIterator,
                                                           const AStarVolume &);
} // namespace _STL
