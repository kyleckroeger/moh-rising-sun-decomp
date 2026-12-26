// AI-assisted reconstruction from GR8E69; see docs/PlayerObject.md.
#include "profile.h"
#include <map>
#include "CameraShake.h"
#include "SceneObjects.h"
void CPlayerObject::SetDetonationTimeForPlayerTurret(float time) { turretWeapon->shootValue2 = time; }
void CPlayerObject::EnterLightVolume(BPDLightVolume *volume) {
    for (WeaponMap::iterator it = weaponMap.begin(); it != weaponMap.end(); ++it)
        ((IMovingSceneNode *)it->second)->EnterLightVolume(volume);
    if (body) ((IMovingSceneNode *)body)->EnterLightVolume(volume);
}
void CPlayerObject::ExitLightVolume(BPDLightVolume *volume) {
    for (WeaponMap::iterator it = weaponMap.begin(); it != weaponMap.end(); ++it)
        ((IMovingSceneNode *)it->second)->ExitLightVolume(volume);
    if (body) ((IMovingSceneNode *)body)->ExitLightVolume(volume);
}
void CPlayerObject::SetLightVolumeTransitionDuration(float duration) {
    for (WeaponMap::iterator it = weaponMap.begin(); it != weaponMap.end(); ++it)
        ((IMovingSceneNode *)it->second)->SetLightVolumeTransitionDuration(duration);
    if (body) ((IMovingSceneNode *)body)->SetLightVolumeTransitionDuration(duration);
}
