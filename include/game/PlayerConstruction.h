// AI-assisted GR8E69 lifetime view. See docs/research/player-lifecycle.md.
// Members with constructors or destructors are declared as real members; the gaps between them and the
// descriptive names follow CameraShake.h, which stays the view for ordinary member access.
#ifndef GAME_PLAYER_CONSTRUCTION_H
#define GAME_PLAYER_CONSTRUCTION_H
#pragma interface
#define SCENE_NODE_MEMBERS // Must precede the first include of SceneNode.h.
#include "profile.h"
#include <map>
#include "MovingNodeConstruction.h"
#include "AIDoodad.h"
#include "Box.h"
#include "Capsule.h"
#include "HearingVolume.h"
#include "CameraConstruction.h"
#include "HeadsUpDisplay.h"
#include "ObjCreatePlayerInit.h"

extern template class WeakPtr<ISceneNode, 8>;
extern template class WeakPtr<CPlayerObject, 8>;

// The contact storage follows the three vectors, as in SoldierConstruction.h, with 128 floor contacts.
struct PlayerConstraints {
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
    Contact firstStorage[128], secondStorage[16];
    Actor actorStorage[16];
    explicit PlayerConstraints(ISceneNode *node) : owner(node) {
        first.UseBuffer(firstStorage, 128);
        second.UseBuffer(secondStorage, 16);
        actors.UseBuffer(actorStorage, 16);
    }
};

class CPlayerObject : public ActorMovingNode {
  public:
    static void operator delete(void *);
    CPlayerObject();
    virtual ~CPlayerObject();

    class CCameraShake {
      public:
        float values[8];
        CCameraShake();
        virtual ~CCameraShake() {}
    };
    class AimAdjust {
      public:
        AimAdjust() : node(0), field_40(0), active(0) {}
        WeakPtr<ISceneNode, 8> node;
        unsigned char unknown_18[8];
        CVector3 target, lastTarget;
        int field_40, active;
        unsigned char unknown_48[8];
    };
    class LookAtTarget {
      public:
        LookAtTarget() : node(0), active(0) {}
        WeakPtr<ISceneNode, 8> node;
        unsigned char unknown_18[8];
        CVector3 target;
        float time;
        int active;
        unsigned char unknown_38[8];
    };
    class TargetFind {
      public:
        struct Target {
            WeakPtr<ISceneNode, 8> node;
            unsigned char flag;
            float distance;
            CVector3 position;
        };
        TargetFind() : player(0), chosen(0), count(0), enabled(0), hudState(0) {
            for (int i = 0; i < 8; ++i) {
                Target &target = targets[i];
                target.node.Assign(0);
                target.distance = 9999.0f;
                target.flag = 0;
            }
            changed = 0;
        }
        WeakPtr<CPlayerObject, 8> player;
        WeakPtr<ISceneNode, 8> chosen;
        Target targets[8];
        int count;
        unsigned char unknown_1b4[12];
        CVector3 field_1c0;
        int enabled;
        unsigned char changed;
        unsigned char unknown_1d5[10];
        unsigned char hudState;
    };
    struct Flags {
        unsigned int unknown_31 : 15;
        bool mmgFreeDown : 1;
        bool mmgRotateWithMech : 1;
        unsigned int unknown_14 : 15;
    };

    CAIPlayerDoodad doodad;              // +0x38
    unsigned char unknown_44[0x50 - 0x44];
    ActorTransform localToWorld;         // +0x50
    ActorTransform cameraMatrix;         // +0x90
    unsigned char unknown_d0[0xe0 - 0xd0];
    CVolBox localBoxVolume;              // +0xe0
    CVolBox worldBoxVolume;              // +0x130
    CVolCapsule localCapsule;            // +0x180
    CVolCapsule worldCapsule;            // +0x1d0
    unsigned char unknown_220[0x230 - 0x220];
    CVector3 velocity, acceleration, force, position; // +0x230
    unsigned char unknown_270[0x290 - 0x270];
    PlayerConstraints constraints;       // +0x290
    CHearingVolume hearing;              // +0xc60
    unsigned char unknown_d38[0xd48 - 0xc60 - sizeof(CHearingVolume)];
    int field_d48;                       // +0xd48
    Flags flags;                         // +0xd4c
    float field_d50, field_d54;
    CCameraShake cameraShake;            // +0xd58
    CCameraShake backgroundShake;        // +0xd7c
    unsigned char unknown_da0[0xdb0 - 0xda0];
    CVector3 cameraOffset;               // +0xdb0
    unsigned char unknown_dc0[0xdd0 - 0xdc0];
    CVector3 field_dd0;                  // +0xdd0
    CVector3 peekBase, peekRight;        // +0xde0
    unsigned char unknown_e00[0xe44 - 0xe00];
    CSprite *flashSprite;                // +0xe44
    unsigned char unknown_e48[0xe60 - 0xe48];
    _STL::map<int, CPlayerWeaponObject *> weaponMap; // +0xe60
    unsigned char unknown_e70[0xe78 - 0xe70];
    CWeapon *thrownWeapon;               // +0xe78
    void *mmgHierarchy;
    CStaticObject *mmgBase;              // +0xe80
    unsigned char unknown_e84[0xea0 - 0xe84];
    ActorTransform mountedOffset, mountedPlayerOffset, mountedSaved, mountedOffsetAlt; // +0xea0
    unsigned char unknown_fa0[0xfe0 - 0xfa0];
    CVector3 mmgMuzzleScale, mmgDirection; // +0xfe0
    int field_1000;
    CSprite *mountedCrosshair;           // +0x1004
    unsigned char unknown_1008[8];
    ActorTransform mmgShellOffset, viewProjection; // +0x1010
    BSObject *lookatTrigger;             // +0x1090
    float lookatAngle, lookatValue;
    unsigned char unknown_109c[4];
    CVector3 field_10a0;                 // +0x10a0
    unsigned char unknown_10b0[0x10e0 - 0x10b0];
    BSGO_Player scriptObject;            // +0x10e0
    unsigned char unknown_112c[0x1150 - 0x10e0 - sizeof(BSGO_Player)];
    CCamera camera;                      // +0x1150
    unsigned char unknown_1404[0x1410 - 0x1150 - sizeof(CCamera)];
    CHeadsUpDisplay hud;                 // +0x1410
    unsigned char unknown_1c50[0x1ca0 - 0x1410 - sizeof(CHeadsUpDisplay)];
    AimAdjust targetFind;                // +0x1ca0
    LookAtTarget lookAt;                 // +0x1cf0
    TargetFind targetSearch;             // +0x1d30
};

typedef char PlayerConstraintsSizeCheck[sizeof(PlayerConstraints) == 0x9d0 ? 1 : -1];
typedef char PlayerTargetFindSizeCheck[sizeof(CPlayerObject::TargetFind) == 0x1e0 ? 1 : -1];
typedef char PlayerSizeCheck[sizeof(CPlayerObject) == 0x1f10 ? 1 : -1];
#endif
