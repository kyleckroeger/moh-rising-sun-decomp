// AI-assisted GR8E69 lifetime views. See docs/SceneObjects.md.
// The secondary bases are scoped to the inherited table offsets. Use
// SceneObjects.h for ordinary member views of the same objects.
#ifndef GAME_ACTOR_CONSTRUCTION_H
#define GAME_ACTOR_CONSTRUCTION_H
#pragma interface
#include "MovingNodeConstruction.h"
#include "LightVolumeManager.h"
#include "Sphere.h"
#include "../game-containers/EALAResource.h"
#include "../game-containers/TargetTypes.h"

namespace EALA {
namespace Character {
class Mesh;
class ChoreographerClient {
  public:
    virtual float GetValue(const char *);
    virtual void OnLocomotionEnd();
};
class Choreographer {
  public:
    explicit Choreographer(ChoreographerClient *);
    ~Choreographer();
    unsigned char storage[0x34];
#include "../game-containers/PoseModifier.h"
};
class Skeleton {
  public:
    Skeleton();
    ~Skeleton();
    unsigned char storage[64];
};
class Opcode {
  public:
    class Handler {
      public:
        virtual int Execute(Opcode &) = 0;
    };
};
}
}

class CAnimObject : public IMovingSceneNode, public EALA::Character::ChoreographerClient, public IGameObject {
  public:
    CAnimObject();
    virtual ~CAnimObject();
    virtual void OnLocomotionEnd();
    // Factory storage is reclaimed separately from object destruction.
    static void operator delete(void *) {}
    class StateDone {
      public:
        StateDone();
        unsigned char storage[12];
    };
    class AO_OpcodeHandler : public EALA::Character::Opcode::Handler {
      public:
        virtual int Execute(EALA::Character::Opcode &);
        CAnimObject *owner;
        AO_OpcodeHandler() : owner(0) {}
    };
    int field_44, field_48;
    float scale;
    int alwaysVisible;
    EALA::Character::Choreographer choreographer;
    EALA::Character::Skeleton skeleton;
    EALA::Resource::Pointer<EALA::Character::Mesh> mesh;
    unsigned char unknown_cc[4];
    ActorTransform transform;
    IVolume *localVolumeType3, *localVolumeType0;
    IVolume *worldVolumeType3, *worldVolumeType0;
    void *script;
    int collisionId;
    void *animatedVolume;
    unsigned char unknown_12c[4];
    CVector3 moveTarget;
    WeakPtr<ISceneNode, 8> weakNode;
    unsigned char unknown_158[0x170 - 0x158];
    CVector3 adjustTarget;
    unsigned char unknown_180[16];
    CVector3 previousPosition, velocity, animMove;
    unsigned char unknown_1c0[32];
    CVector3 committedOffset;
    unsigned char unknown_1f0[16];
    CVector3 pendingOffset;
    unsigned char unknown_210[0x250 - 0x210];
    ActorTransform attachLocation;
    unsigned char unknown_290[0x2a4 - 0x290];
    CLightVolumeManager lightVolumes;
    unsigned char unknown_2c0[4];
    StateDone stateTask;
    AO_OpcodeHandler opcodeHandler;
    int poseEvaluated, stateDone;
};
class CPlayerWeaponObject : public CAnimObject {
  public:
    CPlayerWeaponObject();
    virtual ~CPlayerWeaponObject();
    void FreeAimOverlay();
    void FreeCrosshair();
    CPlayerWeaponObject *previous, *next;
    CPlayerObject *player;
    void *weapon, *aimOverlay, *crosshair, *muzzleFlash;
    unsigned char unknown_2fc[4];
    ActorTransform muzzleMatrix;
    CVector3 field_340, field_350, field_360, field_370;
};

typedef char ActorSizeCheck[sizeof(CAnimObject) == 0x2e0 ? 1 : -1];
#endif
