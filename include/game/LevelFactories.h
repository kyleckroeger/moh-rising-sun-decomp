#ifndef GAME_LEVEL_FACTORIES_H
#define GAME_LEVEL_FACTORIES_H
// Only the static calls are needed here. GlareManager.h uses the SDK types.
class CGlare {
  public:
    static void InitClass();
    static void ShutdownClass();
};
class CAnimObjectFactory {
  public:
    void Init();
    void Shutdown();
};
class CStaticObjectFactory {
  public:
    static void Init();
    static void Shutdown();
};
class CBulletFactory {
  public:
    void Init();
    void Shutdown();
};
class CWeaponFactory {
  public:
    void Init();
    void Shutdown();
};
extern CAnimObjectFactory g_AnimObjFactory;
extern CBulletFactory g_BulletFactory;
extern CWeaponFactory g_WeaponFactory;
extern CBulletFactory *g_pBulletFactory;
extern CWeaponFactory *g_pWeaponFactory;
namespace AI {
    void Initialize();
    void Shutdown();
}
#endif
