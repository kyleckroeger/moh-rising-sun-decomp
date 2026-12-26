// AI-assisted reconstruction from GR8E69; see docs/Weapons.md.
#include "CameraShake.h"
#include <string.h>
#include "AnimObjectFactory.h"
void CPlayerWeaponObject::SetAnimFolder(const char *folder) { strcpy(name, folder); }
void CPlayerWeaponObject::SetWeaponName(const char *value) {
    if (value) strcpy(weaponName, value);
    else weaponName[0] = 0;
}
void SetMuzzleStatusForPlayer(bool, int player) {
    g_scene.GetPlayer(player)->GetCurrentWeapon()->muzzleFlashStatus = 1;
}
void CPlayerWeaponObject::Destroy() { g_AnimObjFactory.ReleaseObject((CAnimObject *)this); }
