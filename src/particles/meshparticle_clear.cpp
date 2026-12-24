// AI-assisted reconstruction from GR8E69. See docs/ParticleRecipes.md.
#include "profile.h"
#include "MeshParticle.h"

void MeshParticleSystem::ReleaseParticles() {
    MeshParticleIterator it;
    it = Particles().begin();
    while (it != ((MeshParticleList *)particles)->end()) {
        MeshParticleIterator next = it;
        ++next;
        ReleaseParticle(Particles(), it);
        it = next;
    }
}
