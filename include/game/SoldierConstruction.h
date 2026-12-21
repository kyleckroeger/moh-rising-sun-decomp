// AI-assisted constructor-only GR8E69 view. See docs/SceneObjects.md.
// The secondary bases are scoped to the inherited table offsets. Use
// SceneObjects.h for the ordinary member views of the same objects.
#ifndef GAME_SOLDIER_CONSTRUCTION_H
#define GAME_SOLDIER_CONSTRUCTION_H
#pragma interface
#include "ActorConstruction.h"
#include "CharacterShadow.h"

namespace EAGL { class Transform; }
struct COORD3;
namespace EALA {
namespace Character {
class AimModifier : public Choreographer::PoseModifier {
  public:
    class Client {
      public:
        virtual void GetTMLocalToWorld(EAGL::Transform &) const = 0;
        virtual void GetTarget(COORD3 &) const = 0;
    };
    explicit AimModifier(Client *);
    virtual ~AimModifier() {}
    virtual void ModifyPose(float, float *);
    struct Joint;
    unsigned char unknown_08[0x13c - 8];
    dwi::fast_vec<Joint> joints;
    dwi::fast_vec<int> path;
};
}
}

class CAISoldierDoodad {
  public:
    CAISoldierDoodad();
    ~CAISoldierDoodad();
    unsigned char storage[12];
};
class CJawController {
  public:
    CJawController();
    unsigned char storage[64];
};

// Same three fast vectors as CClsnConstraintsBase. The original default
// construction walks the two embedded arrays without initializing their words.
struct SoldierConstraints {
    struct Contact {
        float x, y, z, separation;
        Contact() {}
    };
    struct Actor {
        ISceneNode *node;
        int type;
    };
    ISceneNode *owner;
    dwi::fast_vec<Contact> first, second;
    dwi::fast_vec<Actor> actors;
    unsigned char unknown_4c[4];
    Contact firstStorage[96], secondStorage[16];
    Actor actorStorage[16];
    explicit SoldierConstraints(ISceneNode *node) : owner(node) {
        first.UseBuffer(firstStorage, 96);
        second.UseBuffer(secondStorage, 16);
        actors.UseBuffer(actorStorage, 16);
    }
};

class CSoldierObject : public CAnimObject {
  public:
    CSoldierObject();
    virtual ~CSoldierObject();
    virtual void Destroy();
    virtual float GetValue(const char *);
    virtual void OnLocomotionEnd();
    typedef EALA::Character::AimModifier Modifier;
    class AimModifierClient : public Modifier::Client {
      public:
        CSoldierObject *soldier;
        explicit AimModifierClient(CSoldierObject *s) : soldier(s) {}
        virtual void GetTMLocalToWorld(EAGL::Transform &) const;
    };
    class AimClient : public AimModifierClient {
      public:
        explicit AimClient(CSoldierObject *s) : AimModifierClient(s) {}
        virtual void GetTarget(COORD3 &) const;
    };
    class LookAtClient : public AimModifierClient {
      public:
        explicit LookAtClient(CSoldierObject *s) : AimModifierClient(s) {}
        virtual void GetTarget(COORD3 &) const;
    };
    typedef ActorTransform Transform;
    struct Attachment {
        unsigned char unknown_0[16];
        Transform inverse;
        unsigned char unknown_50[32];
    };
    struct Mutex {
        unsigned char storage[28];
        Mutex();
    };
    static int LipSyncFilterUpdate(void *, int, void *, void *, int);
    static void LipSyncFilterInit(void *, int, int);
    static void LipSyncFilterRestore(void *);
    struct Filter {
        CSoldierObject *owner;
        int field4, field8;
        void (*init)(void *, int, int);
        int (*update)(void *, int, void *, void *, int);
        void (*restore)(void *);
    };
    CAISoldierDoodad doodad; // +0x2e0
    unsigned char unknown_2ec[0x340 - 0x2ec];
    SoldierConstraints constraints; // +0x340
    unsigned char unknown_b10[16];
    Transform defaultEmitterMatrix;
    CVector3 upperTranslation;
    unsigned char unknown_b70[0xba0 - 0xb70];
    Attachment attachments[8];
    unsigned char unknown_f20[16];
    Transform emitterMatrix;
    unsigned char unknown_f70[8];
    EALA::Resource::Pointer<EALA::Character::Mesh> headMesh;
    unsigned char unknown_f7c[0xfd0 - 0xf7c];
    CVolSphere local1, world1, local2, world2;
    unsigned char unknown_1050[16];
    CObjectFadeManager fade;
    unsigned char unknown_1070[16];
    CCharacterShadow shadow;
    CJawController jaw;
    unsigned char unknown_10e8[0x1110 - 0x10e8];
    CVector3 field_1110;
    unsigned char unknown_1120[8];
    AimClient aimClient;
    LookAtClient lookAtClient;
    Modifier aim, propAim, headTrack;
    unsigned char unknown_157c[0x159c - 0x157c];
    float lipSyncSum, lipSyncSamples;
    int flagTeam;
    void *aiObject;
    StateDone lowerState, upperState;
    Mutex lipsyncMutex;
    float lipsyncBlendWeight;
    int lipsynchEnabled, japanese;
    Filter lipSyncFilter;
};

typedef char AimModifierSizeCheck[sizeof(EALA::Character::AimModifier) == 0x16c ? 1 : -1];
typedef char SoldierConstraintsSizeCheck[sizeof(SoldierConstraints) == 0x7d0 ? 1 : -1];
#endif
