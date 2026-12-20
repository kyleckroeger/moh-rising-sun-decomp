// AI-assisted reconstruction of the mesh particle system's particle list; see docs/ParticleRecipes.md.
#include "profile.h"
#include "MeshParticle.h"

extern int g_numActiveMeshParticles;
MeshParticle *MeshParticleSystem::AllocParticle(MeshParticleList &list) {
    MeshParticle *particle = 0;
    if (g_numActiveMeshParticles < 100) {
        list.push_back(MeshParticle());
        particle = &list.back();
        g_numActiveMeshParticles++;
    }
    return particle;
}
void MeshParticleSystem::ReleaseParticle(MeshParticleList &list, MeshParticleIterator &it) {
    list.erase(it);
    g_numActiveMeshParticles--;
}
