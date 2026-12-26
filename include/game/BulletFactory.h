// AI-assisted reconstruction from GR8E69; see docs/Bullets.md. The one definition of CBulletFactory and of the
// helper template it holds three times. The class, template and method names and their parameters are from the
// symbol table; member names, and the header's name, are inferred.
#ifndef GAME_BULLET_FACTORY_H
#define GAME_BULLET_FACTORY_H
#include "Bullet.h"
#include "FactoryAllocation.h"
#include "IGameObject.h"

// A pool of one kind of bullet, and the list of those in flight.
template <class T, class P, class E> class CBulletFactoryHelper {
  public:
    CBulletFactoryHelper();
    void Init(P *);
    void Reset();
    void Shutdown();
    T *CreateBullet(E, const CVector3 &, const CVector3 &, float, EClsnId, float, ISceneNode *);
    void DestroyBullet(T *);

    P *properties;              // +0x00
    unsigned char unknown_4[12];
    CGameObjectFactory factory; // +0x10
    T *first;                   // +0x30
    int initialized;            // +0x34
    unsigned char unknown_38[64 - 0x38];
};
typedef CBulletFactoryHelper<CProjectileBullet, ProjectileBulletProperties_struct, EProjectileBulletTypes> ProjectileHelper;
typedef CBulletFactoryHelper<CThrownBullet, ThrownBulletProperties_struct, EThrownBulletTypes> ThrownHelper;

class CBulletFactory {
  public:
    CBulletFactory();
    void Init();
    void Reset();
    void Shutdown();
    CBullet *CreateBullet(int, bool, const CVector3 &, const CVector3 &, float, EClsnId, float, ISceneNode *);
    void DestroyBullet(CBullet *);
    int GetBulletByCRC(unsigned int);
    void *GetBulletSprite(bool, int);
    void LoadBulletParameters();
    void LoadBulletGUISprites();
    void DeleteBulletGUISprites();
    float GetBulletWeight(bool, int);

    ProjectileBulletProperties_struct *projectileProperties; // +0x00
    ThrownBulletProperties_struct *thrownProperties;         // +0x04
    unsigned char unknown_8[16 - 8];
    ProjectileHelper projectiles;        // +0x10
    ProjectileHelper mountedProjectiles; // +0x50; used for collision id 3.
    ThrownHelper thrown;                 // +0x90
    int initialized;                     // +0xd0
    unsigned char unknown_d4[0xe0 - 0xd4];
};
typedef char CBulletFactorySizeCheck[sizeof(CBulletFactory) == 0xe0 ? 1 : -1]; // g_BulletFactory's symbol size.

extern CBulletFactory g_BulletFactory;
extern CBulletFactory *g_pBulletFactory;
#endif
