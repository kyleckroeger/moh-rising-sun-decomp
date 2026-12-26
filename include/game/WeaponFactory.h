// AI-assisted reconstruction from GR8E69; see docs/Weapons.md. The one definition of CWeaponFactory, the pool of
// CWeapon objects and the table of their properties. The methods, their parameters and the map type are from the
// symbol table. Member names, and the header's name, are inferred.
#ifndef GAME_WEAPON_FACTORY_H
#define GAME_WEAPON_FACTORY_H
#include "profile.h"
#include <map>
#include "FactoryAllocation.h"
class CStaticMesh;
class CWeapon;
class ISceneNode;
struct WeaponProperties_struct;

class CWeaponFactory {
  public:
    typedef _STL::map<int, WeaponProperties_struct *> PropertyMap;
    CWeaponFactory();
    void Init();
    void Reset();
    void Shutdown();
    CWeapon *CreateWeapon(int, ISceneNode *, int);
    WeaponProperties_struct *GetWeaponPropertiesByCRC(int, int *);
    CWeapon *CreateWeaponByCRC(int, ISceneNode *, int);
    void DestroyWeapon(CWeapon *);
    void LoadWeaponParameters();
    void LoadWeaponGUISprites();
    void LoadWeaponObjects();
    void DeleteWeaponGUISprites();
    void DeleteWeaponParameters();

    PropertyMap properties;     // +0x00; keyed by the weapon's name CRC.
    CStaticMesh *meshes;        // +0x10; one per distinct model name.
    unsigned char unknown_14[0x20 - 0x14];
    CGameObjectFactory objects; // +0x20
    int initialized;            // +0x40
    int count;                  // +0x44; records in the parameter file.
    unsigned char unknown_48[0x50 - 0x48];
};
typedef char CWeaponFactorySizeCheck[sizeof(CWeaponFactory) == 0x50 ? 1 : -1]; // g_WeaponFactory's symbol size.

extern CWeaponFactory g_WeaponFactory;
extern CWeaponFactory *g_pWeaponFactory;
#endif
