// AI-assisted reconstruction of the mesh particle system's shutdown; see docs/ParticleRecipes.md.
#include "ParticleRecipe.h"
void MeshParticleSystem::Reload() {}
void MeshParticleSystem::DeActivate() {
    flags.dying = 1;
    flags.eternal = 0;
    flags.active = 0;
    deactivationTicks = definition->contents->data[6]->scalar + definition->contents->data[7]->scalar;
}
void MeshParticleSystem::Terminate() {
    flags.running = 0;
    ReleaseParticles();
    MarkForDestruction(1);
}
