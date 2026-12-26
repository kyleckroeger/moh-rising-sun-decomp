// AI-assisted reconstruction from GR8E69; see docs/PlayerObject.md.
#include "profile.h"
#include <map>
#include "CameraShake.h"
int CPlayerObject::SetWeaponEnable(int slot, bool enable) {
    if (weaponMap.find(slot) != weaponMap.end()) {
        weaponMap[slot]->enabled = enable;
        return 1;
    }
    return 0;
}
