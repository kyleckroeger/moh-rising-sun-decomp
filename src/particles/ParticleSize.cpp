#include "ParticleRecipe.h"
void CParticleSystem::GetParticleSize(CVector3 &a, CVector3 &b, float &extra) const {
    SetVectorPrefix(a, definition->contents->data[31]->scalar,
                    definition->contents->data[33]->scalar, 0.0f);
    SetVectorPrefix(b, definition->contents->data[32]->scalar,
                    definition->contents->data[34]->scalar, 0.0f);
    extra = definition->contents->data[35]->scalar;
}
