// AI-assisted integration from GR8E69. See docs/GameContainers.md.
// STLport templates retain their upstream notices.
#include "profile.h"
#include <list>

class Decal {
    unsigned char unknown_00[56] __attribute__((aligned(4)));
};

template void _STL::_List_base<Decal, _STL::allocator<Decal> >::clear();
