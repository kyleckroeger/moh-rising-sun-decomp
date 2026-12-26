#ifndef GAME_LEVEL_FACTORIES_H
#define GAME_LEVEL_FACTORIES_H
#include "WeaponFactory.h"
#include "BulletFactory.h"
#include "StaticObjectFactory.h"
#include "AnimObjectFactory.h"
// Only the static calls are needed here. GlareManager.h uses the SDK types.
class CGlare {
  public:
    static void InitClass();
    static void ShutdownClass();
    static void ResetClass();
};
namespace AI {
    void Initialize();
    void Restart();
    void Shutdown();
}
#endif
