#include "ParticleRecipe.h"
void CProcParticleDef::SetVelMax(float x, float y, float z) {
    contents->data[16]->scalar = x;
    contents->data[17]->scalar = y;
    contents->data[18]->scalar = z;
    if (!(contents->data[13]->scalar <= x))
        contents->data[13]->scalar = x;
    if (!(contents->data[14]->scalar <= y))
        contents->data[14]->scalar = y;
    if (!(contents->data[15]->scalar <= z))
        contents->data[15]->scalar = z;
}
