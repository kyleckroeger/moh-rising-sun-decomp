// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "Weapon.h"
extern "C" int printf(const char *, ...);
extern int g_bUseWeaponSet;

void CBotObject::ChangeWeapon(int index) {
    if (weapons[index].weapon) {
        currentWeaponIndex = index;
        CSoldierObject *soldier = (CSoldierObject *)this;
        printf("Changed Weapon: -> %s\n", soldier->GetCurrentWeapon()->properties->modelName);
        fireDelay = GetClock() + 2.0f;
        if (g_bUseWeaponSet)
            soldier->SetCurrentWeapon(index, 0, false);
    }
}

void CBotObject::RateWeapons() {
    float distance;
    if (enemyInView)
        distance = enemyInView->distance;
    else if (fireBlockState == 6)
        distance = GetCurrentCampingPoint()->range;
    else
        distance = 20.0f;
    int best = -1;
    float highest = -1.0f;
    for (unsigned int i = 0; i < 4; ++i) {
        CWeapon *weapon = ((CSoldierObject *)this)->GetWeapon(i);
        if (weapon && weapon->weaponClass != 7 && weapons[i].weapon) {
            float rating = weapons[i].RateWeapon(weapon, distance);
            if (!(rating <= highest)) {
                highest = rating;
                best = i;
            }
        }
    }
    bestWeaponIndex = best;
}
