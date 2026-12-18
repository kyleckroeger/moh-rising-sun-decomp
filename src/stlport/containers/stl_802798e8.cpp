// AI-assisted integration from GR8E69. See docs/GameContainers.md.
// STLport templates retain their upstream notices.
#include "profile.h"
#include <list>

class MeshParticle {
    unsigned char unknown_00[112];
} __attribute__((aligned(16)));

template void _STL::_List_base<MeshParticle, _STL::allocator<MeshParticle> >::clear();
