#include "ParticleRecipe.h"
void CParticleSystem::GetParticleAlpha(float &a, float &b, float &c) const {
    a = definition->contents->data[25]->value;
    b = definition->contents->data[45]->value;
    c = definition->contents->data[29]->value;
}
