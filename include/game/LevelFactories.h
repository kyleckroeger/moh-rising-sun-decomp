#ifndef GAME_LEVEL_FACTORIES_H
#define GAME_LEVEL_FACTORIES_H
#include "WeaponFactory.h"
#include "BulletFactory.h"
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
extern CAnimObjectFactory g_AnimObjFactory;
namespace AI {
    void Initialize();
    void Restart();
    void Shutdown();
}
#endif
