#ifndef GAME_LEVEL_FACTORIES_H
#define GAME_LEVEL_FACTORIES_H
// Only the static calls are needed here. GlareManager.h uses the SDK types.
class CGlare {
  public:
    static void InitClass();
    static void ShutdownClass();
    static void ResetClass();
};
class CAnimObjectFactory {
  public:
    void Init();
    void Shutdown();
    void Reset();
};
class CStaticObjectFactory {
  public:
    static void Init();
    static void Shutdown();
    static void Reset();
};
class CBulletFactory {
  public:
    void Init();
    void Shutdown();
    void Reset();
};
class CWeaponFactory {
  public:
    void Init();
    void Shutdown();
    void Reset();
};
extern CAnimObjectFactory g_AnimObjFactory;
extern CBulletFactory g_BulletFactory;
extern CWeaponFactory g_WeaponFactory;
extern CBulletFactory *g_pBulletFactory;
extern CWeaponFactory *g_pWeaponFactory;
namespace AI {
    void Initialize();
    void Restart();
    void Shutdown();
}
#endif
