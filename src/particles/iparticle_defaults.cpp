// AI-assisted GR8E69 reconstruction. See docs/research/particle-manager.md.
#include "ParticleRecipe.h"

void IParticleSystem::Init(CParticleDef *) {}
void IParticleSystem::Reload() {}
void IParticleSystem::DeActivate() {}
void IParticleSystem::Terminate() {}
void IParticleSystem::Stop() {}
void IParticleSystem::Start() {}
unsigned int IParticleSystem::IsEternal() const {
    return 0;
}
unsigned int IParticleSystem::IsActive() const {
    return 0;
}
unsigned int IParticleSystem::IsDying() const {
    return 0;
}
unsigned int IParticleSystem::IsMoving() const {
    return 0;
}
unsigned int IParticleSystem::IsRotating() const {
    return 0;
}
unsigned int IParticleSystem::IsDestroyable() const {
    return 0;
}
void IParticleSystem::SetDestroyable(bool) {}
CParticleDef *IParticleSystem::GetDef() const {
    return 0;
}
void IParticleSystem::Profile(bool) {}
CParticleSystem *IParticleSystem::AsProceduralParticleSystem() {
    return 0;
}
const CParticleSystem *IParticleSystem::AsProceduralParticleSystem() const {
    return 0;
}
MeshParticleSystem *IParticleSystem::AsMeshParticleSystem() {
    return 0;
}
const MeshParticleSystem *IParticleSystem::AsMeshParticleSystem() const {
    return 0;
}
void IParticleSystem::Destroy() {}
void IParticleSystem::Reset() {}
