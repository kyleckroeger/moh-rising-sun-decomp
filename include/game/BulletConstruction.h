// AI-assisted GR8E69 lifetime views. See docs/Bullets.md. Only the fields
// participating in construction and destruction are modeled here.
#ifndef GAME_BULLET_CONSTRUCTION_H
#define GAME_BULLET_CONSTRUCTION_H
#pragma interface
#include "MovingNodeConstruction.h"
#include "LightVolumeManager.h"
#include "Fiber.h"
#include "ObjCreateDummy.h"

// The two weak tables and their handlers are reconstructed in src/observers.
extern template class WeakPtr<ISceneNode, 12>;
extern template class WeakPtr<CLight, 8>;

class CBullet : public IMovingSceneNode, public IGameObject {
  public:
    CBullet();
    virtual ~CBullet();
    // Factory-owned storage is reclaimed separately.
    static void operator delete(void *) {}
    EClsnId collisionId;
    int bulletKind;
    unsigned char unknown_48[8];
    CVector3 position, prevPosition;
    ActorTransform localToWorld;
    float field_b0, field_b4;
};

class CProjectileBullet : public CBullet {
  public:
    CProjectileBullet();
    virtual ~CProjectileBullet();
    unsigned char unknown_b8[0xcc - 0xb8];
    WeakPtr<ISceneNode, 12> owner, excluded;
    unsigned char unknown_fc[0x110 - 0xfc];
    CVolFiber localVolume, worldVolume;
};

class CThrownBullet : public CBullet {
  public:
    CThrownBullet();
    virtual ~CThrownBullet();
    unsigned char unknown_b8[0xcc - 0xb8];
    WeakPtr<ISceneNode, 12> owner;
    BSGO_Dummy scriptNode;
    CLightVolumeManager lightVolumes;
    unsigned char unknown_13c[4];
    CVector3 velocity, spin, field_160, field_170, field_180, field_190;
    CVolFiber localVolume, worldVolume;
    WeakPtr<CLight, 8> light;
};

typedef char BulletBaseCheck[sizeof(CBullet) == 0xb8 ? 1 : -1];
typedef char ProjectilePrefixCheck[sizeof(CProjectileBullet) == 0x1b0 ? 1 : -1];
typedef char ThrownPrefixCheck[sizeof(CThrownBullet) == 0x258 ? 1 : -1];
#endif
