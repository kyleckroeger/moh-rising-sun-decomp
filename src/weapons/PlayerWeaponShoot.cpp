// AI-assisted reconstruction from GR8E69. Frontline references and changes in docs/research/frontline-schedules.md.
#include "CameraShake.h"

static const float defaultValue[1] __attribute__((section(".rodata.shoot_default"), aligned(4))) = {-1.0f};

void CPlayerWeaponObject::Shoot(EWeaponShootType type, int value) {
    weapon->Shoot(type, (float)value, defaultValue[0]);
}
