// AI-assisted reconstruction from GR8E69. See docs/ParticleRecipes.md.
#ifndef GAME_MESH_PARTICLE_H
#define GAME_MESH_PARTICLE_H
#include "CVector3.h"
#include <list>
struct MeshParticleColor {
    float r, g, b, a;
    MeshParticleColor() {}
    MeshParticleColor(const MeshParticleColor &v) : r(v.r), g(v.g), b(v.b), a(v.a) {}
    MeshParticleColor operator=(const MeshParticleColor &other) {
        r = other.r;
        g = other.g;
        b = other.b;
        a = other.a;
        return *this;
    }
};

// AddParticles and UpdateParticles establish the field roles. The list stores
// the particle at +16 of a 128-byte node, hence the inferred alignment.
class MeshParticle {
  public:
    CVector3 position, velocity;
    MeshParticleColor color, colorRate;
    CVector3 angles, angularVelocity;
    float life, lifeRate, scale, scaleRate;
    MeshParticle() {}
} __attribute__((aligned(16)));
typedef char MeshParticleSizeCheck[sizeof(MeshParticle) == 112 ? 1 : -1];
typedef _STL::list<MeshParticle, _STL::allocator<MeshParticle> > MeshParticleList;
typedef _STL::_List_iterator<MeshParticle, _STL::_Nonconst_traits<MeshParticle> > MeshParticleIterator;
#endif
