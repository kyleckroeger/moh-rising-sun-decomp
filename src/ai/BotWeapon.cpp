// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "profile.h"
#include "DwiContainers.h"
#include "Sphere.h"
#include <map>
#include "GameObjects.h"
#include "BotWeapon.h"
#include "Weapon.h"

static SGraphPair ShotGun_RangeData[] = {{6, 2}, {35, 0}};
static SGraphPair SMG_RangeData[] = {{0, 1}, {30, 1}, {60, 0.25f}};
static SGraphPair Rifle_RangeData[] = {{10, 0.25f}, {50, 1.5f}};
static SGraphPair Sniper_RangeData[] = {{10, 0.1f}, {70, 2}};
static SGraphPair Pistol_RangeData[] = {{0, 0.6f}, {50, 0.1f}};
static SGraphPair Bazooka_RangeData[] = {{10, 0}, {35, 1.5f}, {60, 1}};
static SGraphPair Ammo_Data[] = {{0, 0}, {1, 0.75f}, {2, 1}};
static SGraphPair ShotGun_IdealRange[] = {{0, 2}, {1, 12}};
static SGraphPair SMG_IdealRange[] = {{0, 4}, {1, 30}};
static SGraphPair Rifle_IdealRange[] = {{0, 30}, {1, 60}};
static SGraphPair Sniper_IdealRange[] = {{0, 40}, {1, 80}};

void CBotWeapon::Init(CWeapon *input, CBotCharacter *character) {
    weapon = 0;
    ammoGraph.Set(Ammo_Data, 3);
    switch (input->weaponClass) {
    case 2:
    case 3:
        if (input->properties->bulletIndex == 21 || input->properties->bulletIndex == 22) {
            distanceGraph.Set(ShotGun_RangeData, 2);
            rangeGraph.Set(ShotGun_IdealRange, 2);
            preference = character->attributes[1];
        } else {
            distanceGraph.Set(Rifle_RangeData, 2);
            rangeGraph.Set(Rifle_IdealRange, 2);
            preference = character->attributes[2];
        }
        break;
    case 4:
        distanceGraph.Set(Sniper_RangeData, 2);
        rangeGraph.Set(Sniper_IdealRange, 2);
        preference = character->attributes[3];
        break;
    case 5:
        distanceGraph.Set(SMG_RangeData, 3);
        rangeGraph.Set(SMG_IdealRange, 2);
        preference = character->attributes[0];
        break;
    case 6:
        distanceGraph.Set(Bazooka_RangeData, 3);
        rangeGraph.Set(SMG_IdealRange, 2);
        preference = character->attributes[4];
        break;
    case 1:
        distanceGraph.Set(Pistol_RangeData, 2);
        rangeGraph.Set(SMG_IdealRange, 2);
        preference = character->attributes[5];
        break;
    default:
        distanceGraph.Set(SMG_RangeData, 3);
        preference = character->attributes[0];
        rangeGraph.Set(SMG_IdealRange, 2);
        break;
    }
}

float CBotWeapon::RateWeapon(CWeapon *input, float distance) {
    if (!weapon)
        return -1.0f;
    float distanceRating = distanceGraph.GetValue(distance);
    int loaded = input->loadedAmmo;
    unsigned int total = input->reserveAmmo + loaded;
    float ammo = ammoGraph.GetValue(total * (1.0f / 60.0f) * input->properties->refireRate);
    float score = distanceRating * ammo * preference;
    rating = score;
    ammoRating = ammo;
    return score;
}

float CBotWeapon::GetIdealRange(CBotCharacter *character) {
    return rangeGraph.GetValue(character->field48);
}
