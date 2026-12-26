// AI-assisted reconstruction from GR8E69; see docs/ParticleRecipes.md. The names of data members and helper types are
// descriptive.
#ifndef GAME_IPARTICLE_SYSTEM_H
#define GAME_IPARTICLE_SYSTEM_H
#pragma interface
#include "SceneNode.h"
#include "ParticleDef.h"

class CParticleSystem;
class MeshParticleSystem;
// Virtual slots 89-107, in the order of the original IParticleSystem table at
// 0x802e2048. Return types repeat the accepted overrides' scoped choices or are
// void placeholders. The zeroed prefix is relative to the scoped scene node.
class IParticleSystem : public IMovingSceneNode {
  public:
    IParticleSystem();
    virtual ~IParticleSystem();
    virtual void Destroy();
    virtual void Reset();
    virtual void Init(CParticleDef *);
    virtual void Reload();
    virtual void DeActivate();
    virtual void Terminate();
    virtual void Stop();
    virtual void Start();
    virtual unsigned int IsEternal() const;
    virtual unsigned int IsActive() const;
    virtual unsigned int IsDying() const;
    virtual unsigned int IsMoving() const;
    virtual unsigned int IsRotating() const;
    virtual unsigned int IsDestroyable() const;
    virtual void SetDestroyable(bool);
    virtual CParticleDef *GetDef() const;
    virtual void Profile(bool);
    virtual CParticleSystem *AsProceduralParticleSystem();
    virtual const CParticleSystem *AsProceduralParticleSystem() const;
    virtual MeshParticleSystem *AsMeshParticleSystem();
    virtual const MeshParticleSystem *AsMeshParticleSystem() const;
};
#endif
