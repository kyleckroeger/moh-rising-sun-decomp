#include "ParticleRecipe.h"
void CParticleSystem::GetParticlePosition(CVector3 &a, CVector3 &b) const {
    SetVectorPrefix(a, definition->contents->data[7]->scalar,
                    definition->contents->data[8]->scalar,
                    definition->contents->data[9]->scalar);
    SetVectorPrefix(b, definition->contents->data[10]->scalar,
                    definition->contents->data[11]->scalar,
                    definition->contents->data[12]->scalar);
}
