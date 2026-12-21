// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "GameSettings.h"

class CShippingCheats {
  public:
    void Reset();
    CheatsView fields;
};

void CShippingCheats::Reset() {
    fields.invincible = false;
    fields.infiniteAmmo = false;
    fields.unknown_8 = false;
    fields.unknown_c = false;
    fields.unknown_10 = 0.0f;
    fields.unknown_14 = false;
    fields.unknown_18 = false;
    fields.keepGrenadeSpeed = false;
    fields.headShotsOnly = false;
    fields.oneHitKills = false;
    fields.oneShotKillsEnemies = false;
    fields.unknown_2c = false;
    fields.hugeArms = false;
    fields.allReplayItems = false;
}
