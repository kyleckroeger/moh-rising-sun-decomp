#include "ParticleRecipe.h"
int CParticleSystem::GetRenderType() const { return definition->contents->data[30]->value; }
int CParticleSystem::GetEmmisionRate() const { return definition->contents->data[3]->value; }
int CParticleSystem::GetEmmisionDelay() const { return definition->contents->data[4]->value; }
float CParticleSystem::GetSystemLifetime() const { return definition->contents->data[5]->scalar; }
float CParticleSystem::GetParticleLifetime() const { return definition->contents->data[36]->scalar; }
void CParticleSystem::GetParticleRotation(float &a, float &b) const {
    a = definition->contents->data[37]->scalar;
    b = definition->contents->data[38]->scalar;
}
