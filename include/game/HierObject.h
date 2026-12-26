// AI-assisted reconstruction from GR8E69; see docs/SceneObjects.md. CHierObject: one node of a tree of attachable objects
// that move together, and CHierAnimObject, a node that carries an animated object. Slot order from the original tables at
// 0x802e6c50 and 0x802e6fe8; member names are descriptive.
#ifndef GAME_HIER_OBJECT_H
#define GAME_HIER_OBJECT_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "AttachableObject.h"
#include "CSGVolume.h"
#include "EALATask.h"
class CHierObject : public CAttachableObject {
  public:
    CHierObject();
    virtual ~CHierObject();
    virtual void BeginUpdate(float);
    virtual void AttemptUpdate(float);
    virtual void OnCollision(const CCollision &);
    virtual void CommitUpdate();
    virtual void Draw(CDrawContext &);
    virtual IVolume *GetWorldBoundingVolume(ISceneNode::EVolumeType) const;
    virtual CVector3 GetWorldLinearVelocity() const;
    virtual int IsVisible(CDrawContext &) const;
    virtual CHierObject *AsHierObject();
    virtual const CHierObject *AsHierObject() const;
    virtual void SerializeSaveData();
    virtual BPDLightVolume *GetLightVolume();
    virtual int GetObjectType() const;
    virtual void StartMotionPlayback(int, int, EBSEventEnum);
    virtual void AttemptScriptMotionUpdate(float);
    virtual void AttemptAnimMotionUpdate(float);
    virtual void CommitScriptMotionUpdate();
    virtual void CommitAnimMotionUpdate();
    // Slots 106-109.
    virtual void CleanUp();
    virtual int SetAnimationState(const char *, int);
    virtual void BeginScriptMotionUpdate(float);
    virtual void BeginAnimMotionUpdate(float);

    void Init(CHierObject *, int, int, int, CVector3 &);
    void SetRotation(CQuaternion &);
    void GetRotation(CQuaternion &);
    CStaticObject *GetSubObject(int);
    void GetAttachPointMatrix(int, CMatrix &);
    void AddObjectToTree(CHierObject *, int, int);
    int RemoveObjectFromTree(CHierObject *, int);
    void AddHierChild(CHierObject *);
    void DoBeginUpdate(float, bool);
    void AttemptUpdateFromMotion(float);
    void AttemptUpdateOfAttachedObjects();
    int SetHierCollisionState(int);
    void CollisionResetMovement();
    IVolume *GetSubVolume(int) const;
    void SetInheritedMatrix(CMatrix &);
    void SetAttachPointMatrix(CMatrix &);
    void SwapOut(CStaticMesh *, MotionData *);
    void ModifyMotionData(MotionData *);
    void RegisterBulletDamage(int, int, int, float);
    float GetBulletDamageMultiplierByClass(int, int);

    struct HierFlags {
        unsigned int disabled : 1;   // Bit 31; BeginUpdate does nothing while set. Descriptive.
        unsigned int mountedGun : 1; // Bit 30; positions the mounted-gun player. Descriptive.
        unsigned int root : 1;       // Bit 29; root of a hierarchy, owns a CSG volume. Descriptive.
        unsigned int collided : 1;   // Bit 28; set by SetHierCollisionState.
        unsigned int unknown_low : 28;
    };
    struct BulletDamage {
        int minClass, maxClass;
        float multiplier;
    };
    CHierObject *firstChild;  // +0x980
    CHierObject *nextSibling; // +0x984
    HierFlags hierFlags;      // +0x988
    int treeIndex;            // +0x98c
    CHierObject *root;        // +0x990
    CCSGVolume csgVolume;     // +0x994; used on root objects.
    CHierObject *subObjects[20]; // +0x9a0; the root's table of the tree by index.
    CheckedMatrix inheritedMatrix;   // +0x9f0
    CheckedMatrix attachPointMatrix; // +0xa30
    CVector3 attachOffset;    // +0xa70
    CVector3 attachDelta;     // +0xa80; added to attachOffset on commit.
    dwi::fast_vec<ISceneNode *> touching; // +0xa90: the animated objects touching this one, collected from contacts.
    ISceneNode *touchingStorage[32]; // +0xaa8; the vector's buffer.
    BulletDamage bulletDamage[2]; // +0xb28; class ranges, unused entries hold -1.
};
typedef char HierObjectSizeCheck[sizeof(CHierObject) == 0xb40 ? 1 : -1];

class CHierAnimObject : public CHierObject {
  public:
    CHierAnimObject();
    virtual ~CHierAnimObject();
    virtual void AttemptUpdate(float);
    virtual void OnCollision(const CCollision &);
    virtual void CommitUpdate();
    virtual void Draw(CDrawContext &);
    virtual IVolume *GetWorldBoundingVolume(ISceneNode::EVolumeType) const;
    virtual CVector3 GetWorldLinearVelocity() const;
    virtual CAnimObject *AsAnimObject();
    virtual const CAnimObject *AsAnimObject() const;
    virtual int FindAttachNode(int, CMatrix *);
    virtual void CleanUp();
    virtual int SetAnimationState(const char *, int);

    void Init(CHierObject *, int, int, int, CVector3 &, CAnimObject *);
    int AttachAnimatedObject();

    // The task an animation runs when it ends: event -1 sends nothing. Member names are inferred.
    class StateDone : public EALA::Task {
      public:
        StateDone();
        virtual void Execute();
        int event;
        ISceneNode *owner;
    };
    CAnimObject *animObject; // +0xb40
    unsigned char unknown_b44[0xb50 - 0xb44];
    CheckedMatrix localTransform; // +0xb50
    StateDone doneState;      // +0xb90
};
// The factory allocates 0xba0 bytes, this size rounded up to 16.
typedef char HierAnimObjectSizeCheck[sizeof(CHierAnimObject) == 0xb9c ? 1 : -1];
#endif
