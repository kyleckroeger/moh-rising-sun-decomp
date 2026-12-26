// AI-assisted reconstruction from GR8E69; see docs/Weapons.md.
#include "CameraShake.h"
#include "WeaponFactory.h"
void CPlayerWeaponObject::Shutdown() {
    if (weapon) g_WeaponFactory.DestroyWeapon(weapon);
    g_scene.Remove(*(ISceneNode *)this);
}
