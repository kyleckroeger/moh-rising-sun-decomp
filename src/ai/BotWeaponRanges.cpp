// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"

float CBotObject::GetMinWeaponRange() {
    return weapons[currentWeaponIndex].rangeGraph.GetValue(0.0f);
}

float CBotObject::GetMaxWeaponRange() {
    return weapons[currentWeaponIndex].rangeGraph.GetValue(1.0f);
}
