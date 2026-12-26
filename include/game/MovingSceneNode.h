// AI-assisted scoped reconstruction; see docs/SceneNode.md. Included by SceneNode.h: a header of its own so that
// each class's table has one owner (#pragma implementation works per header).
#ifndef GAME_MOVING_SCENE_NODE_H
#define GAME_MOVING_SCENE_NODE_H
#pragma interface
#include "SceneNode.h"

// Virtual slots 68-88, introduced after ISceneNode. No IMovingSceneNode table is
// emitted; the order comes from derived tables such as IParticleSystem's.
class IMovingSceneNode : public ISceneNode {
  public:
    virtual ~IMovingSceneNode() {}
    IMovingSceneNode *AsMovingNode();
    const IMovingSceneNode *AsMovingNode() const;
    virtual void Reset();
    virtual void Halt();
    virtual void ApplyForceTo(const CVector3 &, float);
    virtual void SetTMLocalToWorld(const CMatrix &);
    virtual void PreTransform(const CMatrix &);
    virtual void Transform(const CMatrix &);
    virtual void Move(const CVector3 &);
    virtual void Rotate(const CVector3 &, float);
    virtual void Pitch(float);
    virtual void Roll(float);
    virtual void Yaw(float);
    virtual void SetPosition(const CVector3 &);
    virtual void SetBasis(const CVector3 &, const CVector3 &, const CVector3 &);
    virtual void Orthonormalize();
    virtual void EnterLightVolume(BPDLightVolume *);
    virtual void ExitLightVolume(BPDLightVolume *);
    virtual BPDLightVolume *GetLightVolume();
    virtual void SetLightVolumeTransitionDuration(float);
    virtual const char *GetName();
    virtual int GetTeam();
    virtual unsigned char GetPlayerIndex();
};
#endif
