// AI-assisted scoped reconstruction; see docs/SceneNode.md. The scene node interface alone, for files such as skybox.cpp
// that do not hold the strings of the scene's containers; SceneNode.h adds the moving nodes and the scene.
#ifndef MOH_ISCENENODE_H
#define MOH_ISCENENODE_H
#ifndef GAME_WHOLE_FILE
#pragma interface // A fragment must not emit the class table; whole files emit weak copies of it.
#endif
#include "ObserverTypes.h"

class CBullet;
class CAIDoodad;
class CAIObject;
class CAnimObject;
class CAnimatedPlayer;
class CBotObject;
class CCamera;
class CCollisionVolume;
class CSkyBox;
class CHierObject;
class CPlayerObject;
class CPlayerWeaponObject;
class CProjector;
class CSoldierObject;
class CStaticObject;
class CWorldObject;
class CCollision;
class CDrawContext;
class CFog;
class CLight;
class CMatrix;
class CVector3;
class BPDLightVolume;
class IMovingSceneNode;
class IVolume;
struct BSObject;
// Parameter enum; its members are unknown.
enum EClsnId { ClsnIdUnknown = 0 };

// Virtual slots 5-67, in the order of the original ISceneNode table at 0x802e1680.
// Names and parameter types come from original symbols. Return types are not
// encoded in symbols: pointer returns follow the casts' and accessors' overrides,
// and int returns are ABI placeholders; see docs/SceneNode.md. The eight words after
// IObserver's 24 bytes are cleared by the inlined constructor in every derived class;
// their names follow the scene's use, and the last two have no known use.
class ISceneNode : public IObserver {
  public:
    enum EVolumeType { VolumeTypeUnknown = 0 };
    // One end of a node's extent along a sweep axis.
    struct SExtent {
        ISceneNode *node;
        int isBegin;
        float value; // The bound along the axis.
        int unknown0c;
    };
    ISceneNode *previousNode, *nextNode; // +0x18; the scene's list of every node.
    // +0x20; the node's entries in the scene's sweep lists. Moving nodes write their bounds here.
    SExtent *extentMinX, *extentMaxX, *extentMinY, *extentMaxY;
    int field_30, field_34;
    ISceneNode()
        : previousNode(0), nextNode(0), extentMinX(0), extentMaxX(0), extentMinY(0), extentMaxY(0), field_30(0), field_34(0) {}
    virtual ~ISceneNode() {}
    virtual void BeginUpdate(float);
    virtual void UpdateAI(float);
    virtual void CommitAI();
    virtual void AttemptUpdate(float);
    virtual void UpdateCollisionVolumes();
    virtual void OnCollision(const CCollision &);
    virtual int Constrain(float);
    virtual void CommitUpdate();
    virtual void PostUpdate(float);
    virtual void Draw(CDrawContext &);
    virtual int Attach(ISceneNode &, CMatrix *, unsigned int);
    virtual int Detach();
    virtual IVolume *GetLocalBoundingVolume(ISceneNode::EVolumeType) const;
    virtual IVolume *GetWorldBoundingVolume(ISceneNode::EVolumeType) const;
    virtual void GetTMLocalToWorld(CMatrix &) const;
    virtual CVector3 GetWorldLinearVelocity() const;
    virtual void GetPosition(CVector3 &) const;
    virtual void GetCentroid(CVector3 &) const;
    virtual void GetRightward(CVector3 &) const;
    virtual void GetForward(CVector3 &) const;
    virtual void GetUpward(CVector3 &) const;
    virtual int IsVisible(CDrawContext &) const;
    virtual unsigned int IsDrawEnabled() const;
    virtual void SetDrawEnabled(bool);
    virtual EClsnId GetCollisionId() const;
    virtual void SetCollisionId(EClsnId);
    virtual BSObject *GetScriptObject() const;
    virtual void TriggerScriptEvent(int, void *, bool);
    virtual void HandleBulletCollision(CBullet *, const CCollision &);
    virtual IMovingSceneNode *AsMovingNode();
    virtual const IMovingSceneNode *AsMovingNode() const;
    virtual CStaticObject *AsStaticObject();
    virtual const CStaticObject *AsStaticObject() const;
    virtual CHierObject *AsHierObject();
    virtual const CHierObject *AsHierObject() const;
    virtual CWorldObject *AsWorldObject();
    virtual const CWorldObject *AsWorldObject() const;
    virtual CAnimObject *AsAnimObject();
    virtual const CAnimObject *AsAnimObject() const;
    virtual CSoldierObject *AsSoldierObject();
    virtual const CSoldierObject *AsSoldierObject() const;
    virtual CPlayerObject *AsPlayerObject();
    virtual const CPlayerObject *AsPlayerObject() const;
    virtual CAnimatedPlayer *AsAnimatedPlayerObject();
    virtual const CAnimatedPlayer *AsAnimatedPlayerObject() const;
    virtual CPlayerWeaponObject *AsPlayerWeaponObject();
    virtual const CPlayerWeaponObject *AsPlayerWeaponObject() const;
    virtual CLight *AsLight();
    virtual const CLight *AsLight() const;
    virtual CProjector *AsProjector();
    virtual const CProjector *AsProjector() const;
    virtual CBullet *AsBullet();
    virtual const CBullet *AsBullet() const;
    virtual CCollisionVolume *AsCollisionVolume();
    virtual const CCollisionVolume *AsCollisionVolume() const;
    virtual CBotObject *AsBotObject();
    virtual const CBotObject *AsBotObject() const;
    virtual CAIDoodad *GetAIDoodad();
    virtual const CAIDoodad *GetAIDoodad() const;
    virtual CAIObject *GetAIObject();
    virtual void SetAttachedLight(CLight *, const CVector3 &);
    virtual CLight *GetAttachedLight() const;
    virtual void SerializeSaveData();
};

#ifdef GAME_WHOLE_FILE
// Every virtual is inline in the original: each file that needs the class table emits weak copies of them, and their
// constants stay in its pool. See "Weak copies" in docs/WholeFiles.md. While fragments remain, src/scene/SceneNode*.cpp
// define the copies the linker kept; keep the bodies equal.
#include "CMatrix.h"
#include "CVector3.h"

// Also inline in the original, and never expanded: files that call it emit a weak copy. The header it stood in is not
// known. It was not CMatrix.h, because matrix.cpp and flexprop.cpp call it and store no constants for it; the files known to
// store them all read this header. It must follow CMatrix, whose Ident and constructor then keep their calls.
inline void CMatrix::GetSlot(unsigned int slot) {
    if (slot == 0) {
        row[0].x = 1.0f;
        row[0].y = 0.0f;
        row[0].z = 0.0f;
        row[0].w = 0.0f;
        row[1].x = 0.0f;
        row[1].y = 1.0f;
        row[1].z = 0.0f;
        row[1].w = 0.0f;
        row[2].x = 0.0f;
        row[2].y = 0.0f;
        row[2].z = 1.0f;
        row[2].w = 0.0f;
        row[3].x = 0.0f;
        row[3].y = 0.0f;
        row[3].z = 0.0f;
        row[3].w = 1.0f;
    }
}

inline void ISceneNode::BeginUpdate(float) {}
inline void ISceneNode::UpdateAI(float) {}
inline void ISceneNode::CommitAI() {}
inline void ISceneNode::AttemptUpdate(float) {}
inline void ISceneNode::UpdateCollisionVolumes() {}
inline void ISceneNode::OnCollision(const CCollision &) {}
inline int ISceneNode::Constrain(float) { return 1; }
inline void ISceneNode::CommitUpdate() {}
inline void ISceneNode::PostUpdate(float) {}
inline void ISceneNode::Draw(CDrawContext &) {}
inline int ISceneNode::Attach(ISceneNode &, CMatrix *, unsigned int) { return 0; }
inline int ISceneNode::Detach() { return 0; }
inline IVolume *ISceneNode::GetLocalBoundingVolume(ISceneNode::EVolumeType) const { return 0; }
inline IVolume *ISceneNode::GetWorldBoundingVolume(ISceneNode::EVolumeType) const { return 0; }
inline void ISceneNode::GetTMLocalToWorld(CMatrix &matrix) const { matrix.Ident(); }
inline CVector3 ISceneNode::GetWorldLinearVelocity() const { return CVector3(0.0f, 0.0f, 0.0f); }
inline void ISceneNode::GetPosition(CVector3 &position) const { position.x = position.y = position.z = 0.0f; }
inline void ISceneNode::GetCentroid(CVector3 &centroid) const { GetPosition(centroid); }
inline void ISceneNode::GetRightward(CVector3 &axis) const { axis.Set(1.0f, 0.0f, 0.0f); }
inline void ISceneNode::GetForward(CVector3 &axis) const { axis.Set(0.0f, 1.0f, 0.0f); }
inline void ISceneNode::GetUpward(CVector3 &axis) const { axis.Set(0.0f, 0.0f, 1.0f); }
inline int ISceneNode::IsVisible(CDrawContext &) const { return 0; }
inline unsigned int ISceneNode::IsDrawEnabled() const { return 0; }
inline void ISceneNode::SetDrawEnabled(bool) {}
inline EClsnId ISceneNode::GetCollisionId() const { return static_cast<EClsnId>(-1); }
inline void ISceneNode::SetCollisionId(EClsnId) {}
inline BSObject *ISceneNode::GetScriptObject() const { return 0; }
inline void ISceneNode::TriggerScriptEvent(int, void *, bool) {}
inline void ISceneNode::HandleBulletCollision(CBullet *, const CCollision &) {}
inline IMovingSceneNode *ISceneNode::AsMovingNode() { return 0; }
inline const IMovingSceneNode *ISceneNode::AsMovingNode() const { return 0; }
inline CStaticObject *ISceneNode::AsStaticObject() { return 0; }
inline const CStaticObject *ISceneNode::AsStaticObject() const { return 0; }
inline CHierObject *ISceneNode::AsHierObject() { return 0; }
inline const CHierObject *ISceneNode::AsHierObject() const { return 0; }
inline CWorldObject *ISceneNode::AsWorldObject() { return 0; }
inline const CWorldObject *ISceneNode::AsWorldObject() const { return 0; }
inline CAnimObject *ISceneNode::AsAnimObject() { return 0; }
inline const CAnimObject *ISceneNode::AsAnimObject() const { return 0; }
inline CSoldierObject *ISceneNode::AsSoldierObject() { return 0; }
inline const CSoldierObject *ISceneNode::AsSoldierObject() const { return 0; }
inline CPlayerObject *ISceneNode::AsPlayerObject() { return 0; }
inline const CPlayerObject *ISceneNode::AsPlayerObject() const { return 0; }
inline CAnimatedPlayer *ISceneNode::AsAnimatedPlayerObject() { return 0; }
inline const CAnimatedPlayer *ISceneNode::AsAnimatedPlayerObject() const { return 0; }
inline CPlayerWeaponObject *ISceneNode::AsPlayerWeaponObject() { return 0; }
inline const CPlayerWeaponObject *ISceneNode::AsPlayerWeaponObject() const { return 0; }
inline CLight *ISceneNode::AsLight() { return 0; }
inline const CLight *ISceneNode::AsLight() const { return 0; }
inline CProjector *ISceneNode::AsProjector() { return 0; }
inline const CProjector *ISceneNode::AsProjector() const { return 0; }
inline CBullet *ISceneNode::AsBullet() { return 0; }
inline const CBullet *ISceneNode::AsBullet() const { return 0; }
inline CCollisionVolume *ISceneNode::AsCollisionVolume() { return 0; }
inline const CCollisionVolume *ISceneNode::AsCollisionVolume() const { return 0; }
inline CBotObject *ISceneNode::AsBotObject() { return 0; }
inline const CBotObject *ISceneNode::AsBotObject() const { return 0; }
inline CAIDoodad *ISceneNode::GetAIDoodad() { return 0; }
inline const CAIDoodad *ISceneNode::GetAIDoodad() const { return 0; }
inline CAIObject *ISceneNode::GetAIObject() { return 0; }
inline void ISceneNode::SetAttachedLight(CLight *, const CVector3 &) {}
inline CLight *ISceneNode::GetAttachedLight() const { return 0; }
inline void ISceneNode::SerializeSaveData() {}
#endif
#endif
