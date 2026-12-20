// AI-assisted reconstruction from GR8E69. See docs/ParticleRecipes.md.
#ifndef GAME_MESH_PARTICLE_H
#define GAME_MESH_PARTICLE_H
#include "ParticleRecipe.h"
#include <list>
// A live particle, 112 bytes. The copy constructor establishes the layout; field names are
// placeholders. The list stores it at +16 of a 128-byte node, hence the inferred alignment.
class MeshParticle {
  public:
    CVector3 v0, v1;
    float color0[4], color1[4];
    CVector3 v2, v3;
    float unknown_60[4];
    MeshParticle() {}
    MeshParticle(const MeshParticle &);
} __attribute__((aligned(16)));
#endif
