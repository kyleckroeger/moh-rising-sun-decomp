// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotWeapon.h"
#include "Weapon.h"

static const float unavailable[] __attribute__((section(".rodata.unavailable"), aligned(4))) = {-1.0f};

float CBotWeapon::RateWeapon(CWeapon *input, float distance) {
    if (!weapon)
        return unavailable[0];
    float distanceRating = distanceGraph.GetValue(distance);
    int loaded = input->loadedAmmo;
    unsigned int total = input->reserveAmmo + loaded;
    float ammo = ammoGraph.GetValue(total * (1.0f / 60.0f) * input->properties->refireRate);
    float score = distanceRating * ammo * preference;
    rating = score;
    ammoRating = ammo;
    return score;
}
