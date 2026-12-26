#include "ParticleRecipe.h"
void CProcParticleDef::SetVelMin(float x, float y, float z) {
    contents->data[13]->scalar = x;
    contents->data[14]->scalar = y;
    contents->data[15]->scalar = z;
    if (!(contents->data[16]->scalar >= x))
        contents->data[16]->scalar = x;
    if (!(contents->data[17]->scalar >= y))
        contents->data[17]->scalar = y;
    if (!(contents->data[18]->scalar >= z))
        contents->data[18]->scalar = z;
}
