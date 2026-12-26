#include "ParticleRecipe.h"
bool CProcParticleDef::IsValid() { return contents != 0; }
void CProcParticleDef::SetEmitDelay(int x) {
    if (x <= 0)
        x = 1;
    contents->data[4]->value = x;
}
void CProcParticleDef::SetEmitRate(int x) {
    if (x <= 0)
        x = 1;
    contents->data[3]->value = x;
}
