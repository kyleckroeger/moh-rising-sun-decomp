#include "ParticleRecipe.h"
void CParticleSystem::GetParticleVelocity(CVector3 &a, CVector3 &b) const {
    SetVectorPrefix(a, definition->contents->data[13]->scalar,
                    definition->contents->data[14]->scalar,
                    definition->contents->data[15]->scalar);
    SetVectorPrefix(b, definition->contents->data[16]->scalar,
                    definition->contents->data[17]->scalar,
                    definition->contents->data[18]->scalar);
}
