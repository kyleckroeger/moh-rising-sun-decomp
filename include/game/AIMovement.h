// AI-assisted reconstruction from GR8E69; see docs/Paths.md.
#ifndef GAME_AI_MOVEMENT_H
#define GAME_AI_MOVEMENT_H
#include "CAIPhysics.h"
#include "CAILocomotion.h"

class CThrownBullet;
// Scoped view of an AI object's script instance data: the move point is at +0xa4.
struct AIScriptDataView {
    unsigned char unknown00[0x5c];
    float visionRange; // +0x5c; used as the line-of-sight distance.
    unsigned char unknown60[0x84 - 0x60];
    int grenadeSlot;   // +0x84; the weapon slot holding grenades, or -1.
    CThrownBullet *grenade; // +0x88; the live grenade the soldier answers.
    unsigned char unknown8c[0xa4 - 0x8c];
    BS_STRUCT_Vector_struct movePoint;
    float grenadeShot; // +0xb0; CAITargeting::TestGrenadeShot's result.
};

#endif
