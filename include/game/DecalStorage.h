// AI-assisted scoped GR8E69 layout. See docs/Rendering.md.
#ifndef DECAL_MANAGER_STORAGE
#define DECAL_MANAGER_STORAGE
#include "profile.h"
#include <list>
#include <vector>
#include "Toilet.h"
#include "EAGLDraw.h"
class DecalSet;
class Decal {
  public:
    COORD3 vertices[4];
    float fade;
    DecalSet *set;
};
class DecalSet {
  public:
    _STL::list<Decal> decals;
    EAGL::TAR *texture;
    LevelFileContentsStruct_ *resource;
    DecalSet(_STL::allocator<Decal> &);
    DecalSet(const DecalSet &);
};

#include "DecalManager.h"
typedef char DecalSetStrideCheck[sizeof(DecalSet) == 16 ? 1 : -1];
typedef char DecalManagerSizeCheck[sizeof(CDecalManager) == 300 ? 1 : -1];
#endif
