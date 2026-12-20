// AI-assisted reconstruction from GR8E69. See docs/ParticleRecipes.md.
#include "profile.h"
#include "MeshParticle.h"

MeshParticleSystem::~MeshParticleSystem() {
    flags.running = 0;
    Particles().~MeshParticleList();
}
