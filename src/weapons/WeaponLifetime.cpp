// AI-assisted GR8E69 reconstruction. See docs/Weapons.md.
#include "WeaponConstruction.h"

CWeapon::CWeapon() {
    reserveAmmo = 0;
    loadedAmmo = 0;
    crc = 0;
    refireTimer = 0.0f;
    shootType = 1;
    properties = 0;
    shootValue2 = -1.0f;
    field_24 = 0;
}

CWeapon::~CWeapon() {}
