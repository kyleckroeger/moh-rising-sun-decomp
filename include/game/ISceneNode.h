// AI-assisted scoped reconstruction; see docs/SceneNode.md. The scene node interface alone, for files such as skybox.cpp
// that do not hold the strings of the scene's containers; SceneNode.h adds the moving nodes and the scene.
#ifndef MOH_ISCENENODE_H
#define MOH_ISCENENODE_H
#pragma interface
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
#endif
