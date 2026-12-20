// AI-assisted reconstruction from GR8E69. See docs/ParticleRecipes.md.
#include "ParticleRecipe.h"

MeshParticleSystem *MeshParticleSystem::Create(CParticleDef *def) {
    int priority = def->AsMeshDef()->contents->entries[1]->value.integer;
    MeshParticleSystem *system = AllocSystem(priority);
    if (system) {
        system = new (system) MeshParticleSystem;
        system->Init(def);
    }
    return system;
}
