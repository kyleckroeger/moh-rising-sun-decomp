// AI-assisted reconstruction from GR8E69: a decal and the decals of one texture. See docs/Rendering.md.
#ifndef GAME_DECAL_STORAGE_H
#define GAME_DECAL_STORAGE_H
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

typedef char DecalSetStrideCheck[sizeof(DecalSet) == 16 ? 1 : -1];
#endif
