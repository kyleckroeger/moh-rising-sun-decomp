// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "Weapon.h"

int CBotObject::RetreatForAmmo() {
    float threshold = 0.75f - character.skills[0] * 0.5f;
    for (int i = 0; i < 4; ++i)
        if (!(weapons[i].rating <= threshold))
            return 0;
    if (!(weapons[currentWeaponIndex].ammoRating >= 1.0f)) {
        lowAmmoWeaponCRC = ((CSoldierObject *)this)->GetWeapon(currentWeaponIndex)->crc;
        return 1;
    }
    return 0;
}
