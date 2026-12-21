// AI-assisted GR8E69 constructor views. See docs/SceneObjects.md.
// The member offsets correspond to the gameplay views in AIBot.h.
#ifndef GAME_BOT_CONSTRUCTION_H
#define GAME_BOT_CONSTRUCTION_H
#pragma interface
#include "SoldierConstruction.h"
#include "AnimatedVolume.h"

class CGraph {
  public:
    CGraph();
    unsigned char storage[8];
};

class CBotCharacter {
  public:
    CBotCharacter();
    unsigned char storage[0x5c];
};

class CSplinePath {
  public:
    CSplinePath();
    unsigned char storage[0x130];
};

class CBotObject : public CSoldierObject {
  public:
    CBotObject();
    virtual ~CBotObject();
    virtual float GetValue(const char *);
    struct Enemy {
        unsigned char unknown_00[0x10];
        CVector3 position, displacement;
        unsigned char unknown_30[0x20];
    };
    struct Weapon {
        float rating, ammoRating;
        CGraph distanceGraph, ammoGraph, rangeGraph;
        float preference;
        int weapon;
    };
    unsigned char unknown_1604[0x16e0 - sizeof(CSoldierObject)];
    CVector3 soundOffset, soundPosition;
    unsigned char unknown_1700[16];
    CAnimatedVolume localVolume;
    unsigned char unknown_1744[0x40 - sizeof(CAnimatedVolume)];
    CAnimatedVolume worldVolume;
    unsigned char unknown_1784[0x40 - sizeof(CAnimatedVolume)];
    Enemy enemyInfo[8];
    unsigned char unknown_1a10[16];
    Weapon weapons[4];
    CBotCharacter character;
    unsigned char unknown_1b1c[0x1b30 - 0x1b1c];
    CVector3 lookDirection, lookTarget, moveTarget, field_1b60;
    CVector3 coverPositions[5];
    unsigned char unknown_1bc0[32];
    CVector3 threatPositions[5];
    unsigned char unknown_1c30[0x1ca0 - 0x1c30];
    CVector3 grenadePosition;
    unsigned char unknown_1cb0[16];
    CVector3 field_1cc0;
    unsigned char unknown_1cd0[0x1d00 - 0x1cd0];
    CSplinePath spline;
    unsigned char unknown_1e30[16];
    CVector3 teamCentre;
    unsigned char unknown_1e50[16];
    CVector3 retreatFrom;
    unsigned char unknown_1e70[12];
    CGraph aimResponse;
    unsigned char unknown_1e84[16];
    unsigned char playerIndex;
    unsigned char unknown_1e95[0x1ed0 - 0x1e95];
    CVector3 recoveryPosition;
    unsigned char unknown_1ee0[0x1f10 - 0x1ee0];
    CVector3 repeatStart, repeatGoal;
};

typedef char BotPrefixCheck[sizeof(CBotObject) == 0x1f30 ? 1 : -1];
#endif
