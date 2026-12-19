// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "Weapon.h"

int CBotObject::CanThrowGrenade() {
    if (grenadeDelay >= 0.0f || grenadePending)
        return 0;
    CWeapon *weapon = (CWeapon *)GetGrenade();
    if (weapon && weapon->reserveAmmo > 0 && weapon->field_310 <= 0.0f)
        return 1;
    return 0;
}
