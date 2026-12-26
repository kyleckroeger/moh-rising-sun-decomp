// AI-assisted reconstruction from GR8E69. See docs/ParticleRecipes.md.
#include "ParticleRecipe.h"

CParticleSystem *CParticleSystem::Create(CParticleDef *def) {
    int priority = def->AsProcDef()->contents->data[1]->value;
    CParticleSystem *system = AllocSystem(priority);
    if (system) {
        system = new (system) CParticleSystem;
        system->Init(def);
    }
    return system;
}
