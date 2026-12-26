// AI-assisted scoped reconstruction; see docs/SceneNode.md. Included by SceneNode.h: a header of its own so that
// each class's table has one owner (#pragma implementation works per header).
#ifndef GAME_MOVING_SCENE_NODE_H
#define GAME_MOVING_SCENE_NODE_H
#ifndef GAME_WHOLE_FILE
#pragma interface // A fragment must not emit the class table; whole files emit weak copies of it.
#endif
#include "ISceneNode.h"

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

#ifdef GAME_WHOLE_FILE
// Inline in the original, as in ISceneNode.h; src/scene/MovingNode*.cpp define the kept copies.
inline void IMovingSceneNode::ApplyForceTo(const CVector3 &, float) {}
inline void IMovingSceneNode::EnterLightVolume(BPDLightVolume *) {}
inline void IMovingSceneNode::ExitLightVolume(BPDLightVolume *) {}
inline BPDLightVolume *IMovingSceneNode::GetLightVolume() { return 0; }
inline void IMovingSceneNode::SetLightVolumeTransitionDuration(float) {}
inline const char *IMovingSceneNode::GetName() { return 0; }
inline int IMovingSceneNode::GetTeam() { return 0; }
inline unsigned char IMovingSceneNode::GetPlayerIndex() { return 0; }
inline void IMovingSceneNode::SetTMLocalToWorld(const CMatrix &) {}
inline void IMovingSceneNode::Reset() {}
inline void IMovingSceneNode::Halt() {}
inline void IMovingSceneNode::PreTransform(const CMatrix &) {}
inline void IMovingSceneNode::Transform(const CMatrix &) {}
inline void IMovingSceneNode::Move(const CVector3 &) {}
inline void IMovingSceneNode::Rotate(const CVector3 &, float) {}
inline void IMovingSceneNode::Pitch(float) {}
inline void IMovingSceneNode::Roll(float) {}
inline void IMovingSceneNode::Yaw(float) {}
inline void IMovingSceneNode::SetPosition(const CVector3 &) {}
inline void IMovingSceneNode::SetBasis(const CVector3 &, const CVector3 &, const CVector3 &) {}
inline void IMovingSceneNode::Orthonormalize() {}
inline IMovingSceneNode *IMovingSceneNode::AsMovingNode() { return this; }
inline const IMovingSceneNode *IMovingSceneNode::AsMovingNode() const { return this; }
#endif
#endif
