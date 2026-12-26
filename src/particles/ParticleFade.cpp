#include "ParticleRecipe.h"
void CParticleSystem::GetParticleFade(float &a, float &b) const {
    a = definition->contents->data[47]->scalar;
    b = definition->contents->data[48]->scalar;
}
