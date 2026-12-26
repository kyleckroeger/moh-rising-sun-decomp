// AI-assisted reconstruction from GR8E69: how a bot rates one of its weapons. See docs/Behaviors.md.
#ifndef GAME_BOT_WEAPON_H
#define GAME_BOT_WEAPON_H
#include "BotCharacter.h"
#include "Graph.h"
class CWeapon;
// One entry of the bot's weapon table (40 bytes, from +0x1a20); the field names are inferred.
class CBotWeapon {
public:
    float GetIdealRange(CBotCharacter *);
    float RateWeapon(CWeapon *, float);
    void Init(CWeapon *, CBotCharacter *);
    float rating;      // +0x00; compared by ChooseWeapon and RetreatForAmmo.
    float ammoRating;  // +0x04
    CGraph distanceGraph; // +0x08
    CGraph ammoGraph;     // +0x10
    CGraph rangeGraph;    // +0x18, supplies minimum, maximum and ideal range
    float preference;     // +0x20
    int weapon;        // +0x24, possession flag. AddWeaponSet writes zero or one.
};
#endif
