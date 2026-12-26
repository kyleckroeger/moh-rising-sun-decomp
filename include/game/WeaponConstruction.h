// AI-assisted GR8E69 lifetime view. See docs/Weapons.md.
#ifndef GAME_WEAPON_CONSTRUCTION_H
#define GAME_WEAPON_CONSTRUCTION_H
#pragma interface
#include "ObjCreateDummy.h"
#include "StaticObject.h"
#include "../game-containers/EALAResource.h"

namespace EALA { namespace Character { class State; } }
struct WeaponProperties_struct;

class CWeapon : public CStaticObject {
  public:
    CWeapon();
    virtual ~CWeapon();
    unsigned char unknown_2f0[16];
    WeaponProperties_struct *properties;
    EALA::Resource::Pointer<EALA::Character::State> state;
    int crc;
    short reserveAmmo, loadedAmmo;
    float refireTimer;
    int shootType;
    float shootValue;
    int bulletClass, weaponClass;
    float shootValue2;
    unsigned char unknown_328[8];
    CVector3 direction, position;
    unsigned int highFlags : 7;
    unsigned int field_24 : 1;
    unsigned int lowFlags : 24;
    unsigned char unknown_354[0x370 - 0x354];
    ISceneNode *holder;
    BSGO_Dummy trigger;
};

typedef char WeaponPrefixCheck[sizeof(CWeapon) == 0x3b0 ? 1 : -1];
#endif
