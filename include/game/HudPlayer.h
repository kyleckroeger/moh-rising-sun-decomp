// GR8E69 HUD view of the player fields and methods in CameraShake.h.
#ifndef GAME_HUD_PLAYER_H
#define GAME_HUD_PLAYER_H
#include "Weapon.h"

class CPlayerWeaponObject {
public:
    char unknown000[0x2ec];
    CWeapon *weapon;
    CSprite *aimOverlay;
    CSprite *crosshair;
    char unknown2f8[0x3b4 - 0x2f8];
    char weaponName[0x3d2 - 0x3b4];
    char name[0x3f0 - 0x3d2];
    unsigned int flags;
};
class CPlayerObject {
public:
    CWeapon *GetCurrentWeapon() const;
    CPlayerWeaponObject *GetCurrentPlayerWeapon() const;
    int GetCurrentWeaponClipAmoCount() const;
    int GetCurrentWeaponReserveAmoCount() const;
    int GetNumGrenades() const;
    void *GetCurrentBulletSprite() const;

    char unknown000[0xd44];
    unsigned int pathFlags;
    char unknownD48[4];
    unsigned int flags;
    char unknownD50[4];
    float flashTime;
    char unknownD58[0xe48 - 0xd58];
    CSprite *binocularOverlay;
    char unknownE4C[0xe78 - 0xe4c];
    CWeapon *thrownWeapon;
};

#endif
