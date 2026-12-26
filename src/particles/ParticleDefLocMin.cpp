#include "ParticleRecipe.h"
void CProcParticleDef::SetLocMin(float x, float y, float z) {
    contents->data[7]->scalar = x;
    contents->data[8]->scalar = y;
    contents->data[9]->scalar = z;
    if (!(contents->data[10]->scalar >= x))
        contents->data[10]->scalar = x;
    if (!(contents->data[11]->scalar >= y))
        contents->data[11]->scalar = y;
    if (!(contents->data[12]->scalar >= z))
        contents->data[12]->scalar = z;
}
