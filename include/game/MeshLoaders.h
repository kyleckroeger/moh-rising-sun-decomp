#ifndef GAME_MESH_LOADERS_H
#define GAME_MESH_LOADERS_H
#include "EAGLLoader.h"
// The loader pair immediately follows the two part pointers in the mesh image.
struct MeshLoaders {
    unsigned int unknown[10];
    EALA::Resource::Pointer<EALA::EAGLLoader> loaders[2];
};
#endif
