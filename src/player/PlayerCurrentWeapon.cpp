// AI-assisted reconstruction from GR8E69; see docs/PlayerObject.md.
#include "profile.h"
#include <map>
#include "CameraShake.h"
#include "SceneObjects.h"
CPlayerWeaponObject *CPlayerObject::GetCurrentPlayerWeapon() const {
    if (pathBits.meleeImmune) return 0;
    return currentWeapon;
}
CWeapon *CPlayerObject::GetCurrentWeapon() const {
    if (pathBits.meleeImmune) return mountedWeapon;
    else if (currentWeapon) return currentWeapon->weapon;
    else return 0;
}
CPlayerWeaponObject *CPlayerObject::GetWeaponByCRC(int crc) const {
    WeaponMap::const_iterator it = weaponMap.find(crc);
    if (it != weaponMap.end()) return it->second;
    return 0;
}
void CPlayerObject::FreeBinocularOverlay() {
    if (binocularOverlay) {
        delete binocularOverlay;
        binocularOverlay = 0;
    }
}
