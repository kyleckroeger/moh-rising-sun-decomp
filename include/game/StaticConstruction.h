// AI-assisted GR8E69 lifetime views. See docs/SceneObjects.md.
// The storage gaps and descriptive names follow SceneObjects.h and Thrown.h.
#ifndef GAME_STATIC_CONSTRUCTION_H
#define GAME_STATIC_CONSTRUCTION_H
#pragma interface
#include "MovingNodeConstruction.h"
#include "LightVolumeManager.h"
#include "ObjCreateDummy.h"
#include "Sphere.h"
#include "CSGVolume.h"
#include "CQuaternion.h"
#include "AISplinePath.h"

extern template class WeakPtr<CLight, 8>;

class CStaticObject : public IMovingSceneNode, public IGameObject {
  public:
    CStaticObject();
    virtual ~CStaticObject();
    // Storage is reclaimed by the factory.
    static void operator delete(void *) {}
    int field_40, field_44, field_48;
    void *model;
    ActorTransform transform;
    float field_90;
    unsigned char unknown_94[12];
    CAISplinePathTraversal lookTraversal, pathTraversal;
    float pathSpeed, pathField104, pathMaxSpeed, pathAcceleration, pathTurnSlowdown;
    void *pathFollowTarget;
    float pathFollowDistanceSquared;
    unsigned char unknown_11c[16];
    int pathState;
    IVolume *local3, *local0, *world3, *world0;
    void *script;
    unsigned char unknown_144[12];
    CVector3 animPosition, motionStartPosition;
    unsigned char unknown_170[32];
    CVector3 velocity, pathPosition;
    unsigned char unknown_1b0[0x1e8 - 0x1b0];
    float scriptMoveTime, scriptRotateTime;
    unsigned char unknown_1f0[0x20c - 0x1f0];
    int collisionId;
    unsigned char unknown_210[8];
    unsigned int drawEnabled : 1;
    unsigned int scriptMoving : 1;
    unsigned int scriptRotating : 1;
    unsigned int scriptScaling : 1;
    unsigned int hasMotion : 1;
    unsigned int motionPlaying : 1;
    unsigned int playReverse : 1;
    unsigned int allowCollisionDamage : 1;
    unsigned int pathFlag1 : 1;
    unsigned int dumpObject : 1;
    unsigned int attached : 1;
    unsigned int unknown_20 : 1;
    unsigned int low : 20;
    int mechFlags;
    CVector3 pathDest;
    float pathPreviousSpeed;
    int motionEvent, motionFrame, motionEnd, motionFrameCount;
    float motionElapsed;
    int motionSpeed, motionStart;
    unsigned char unknown_250[0x288 - 0x250];
    float dumpAge;
    int motionSpeedKey;
    void *motionFrames;
    WeakPtr<CLight, 8> attachedLight;
    unsigned char unknown_2ac[4];
    CVector3 attachedLightOffset;
    CLightVolumeManager lightVolumes;
    CObjectFadeManager fade;
    float destructionTimer;
};

class CAttachableObject : public CStaticObject {
  public:
    CAttachableObject();
    virtual ~CAttachableObject();
    unsigned char unknown_2f0[16];
    ISceneNode *children[20];
    ActorTransform childMatrices[20];
    unsigned char unknown_850[0x940 - 0x850];
    ActorTransform mountBase;
};

class CHierObject : public CAttachableObject {
  public:
    CHierObject();
    virtual ~CHierObject();
    unsigned char unknown_980[0x994 - 0x980];
    CCSGVolume volume;
    CHierObject *subObjects[20];
    ActorTransform inheritedMatrix, attachPointMatrix;
    CVector3 attachOffset, attachDelta;
    dwi::fast_vec<ISceneNode *> touching;
    unsigned char unknown_aa8[0xb40 - 0xaa8];
};

class CHierAnimObject : public CHierObject {
  public:
    CHierAnimObject();
    virtual ~CHierAnimObject();
    struct StateDone {
        StateDone();
        unsigned char storage[12];
    };
    CAnimObject *animObject;
    unsigned char unknown_b44[12];
    ActorTransform localTransform;
    StateDone doneState;
};

class CAITankDoodad {
  public:
    CAITankDoodad();
    ~CAITankDoodad();
    unsigned char storage[12];
};
class CTankObject : public CHierObject {
  public:
    CTankObject();
    virtual ~CTankObject();
    void CommonInit();
    CAITankDoodad doodad;
    unsigned char unknown_b4c[0xb90 - 0xb4c];
    CVolSphere local, world;
    CVector3 field_bd0, field_be0;
};

class CThrownObject : public CStaticObject {
  public:
    CThrownObject();
    virtual ~CThrownObject();
    unsigned char unknown_2f0[32];
    CVector3 lastVelocity, field_320, stepVelocity;
    CQuaternion rollOrientation;
    void *definition;
    int pendingSound;
    BSGO_Dummy scriptNode;
    unsigned int high : 4;
    unsigned int deleted : 1;
    unsigned int marked : 1;
    unsigned int otherFlags : 26;
    int state, impactSound, drawArgument;
};

typedef char StaticPrefixCheck[sizeof(CStaticObject) == 0x2f0 ? 1 : -1];
typedef char AttachmentPrefixCheck[sizeof(CAttachableObject) == 0x980 ? 1 : -1];
typedef char HierarchyPrefixCheck[sizeof(CHierObject) == 0xb40 ? 1 : -1];
#endif
