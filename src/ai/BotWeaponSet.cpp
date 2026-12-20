// AI-assisted reconstruction from GR8E69. See docs/research/bot-weapons.md.
#include "SceneObjects.h"
#include "AIBot.h"
#include "Toilet.h"
#include "Weapon.h"

class CWeaponFactory {
  public:
    CWeapon *CreateWeaponByCRC(int, ISceneNode *, int);
};
extern CWeaponFactory g_WeaponFactory;
extern int g_levelWeaponSetID;
extern int g_bBotsStartWithOneWeapon;
extern int g_bBotStartWeapon;
void DebugMsg(const char *, ...);

void CBotObject::AddWeaponSet() {
    LevelFileContentsStruct_ *set = TLT_FindNextResourceByTypeAndVal((TLTResourceID)13, 0, g_levelWeaponSetID, 0);
    int count = set->data[2]->count;
    for (int i = 0; i < count; ++i) {
        int owned = 0;
        if (set->data[3]->values[i])
            owned = 1;
        int crc = set->data[2]->values[i];
        int ammo = set->data[5]->values[i];
        if (g_bBotsStartWithOneWeapon)
            owned = i == g_bBotStartWeapon;
        if (!owned)
            ammo = 0;
        ((CSoldierObject *)this)->AddWeapon(i, crc, ammo);
        weapons[i].weapon = owned;
    }
    int crc = set->data[1]->value;
    if (crc) {
        int ammo = set->data[4]->value;
        grenade = g_WeaponFactory.CreateWeaponByCRC(crc, (ISceneNode *)this, ammo);
        DebugMsg("Initializing player grenade CRC 0x%08x, start ammo %d \n", crc, ammo);
    } else
        DebugMsg("Not initializing bot grenade. \n");
}

static inline void ResetAmmo(CWeapon *weapon, int amount) {
    if (amount > weapon->properties->infoValue1)
        amount = weapon->properties->infoValue1;
    weapon->reserveAmmo = amount;
    weapon->loadedAmmo = 0;
    weapon->DoneReloading();
}

void CBotObject::ResetWeaponSet() {
    LevelFileContentsStruct_ *set = TLT_FindNextResourceByTypeAndVal((TLTResourceID)13, 0, g_levelWeaponSetID, 0);
    int count = set->data[2]->count;
    for (int i = 0; i < count; ++i) {
        int ammo = set->data[5]->values[i];
        int owned = 0;
        if (set->data[3]->values[i])
            owned = 1;
        if (g_bBotsStartWithOneWeapon)
            owned = i == g_bBotStartWeapon;
        if (!owned)
            ammo = 0;
        CWeapon *weapon = ((CSoldierObject *)this)->GetWeapon(i);
        if (weapon)
            ResetAmmo(weapon, ammo);
        weapons[i].weapon = owned;
    }
    CWeapon *weapon = (CWeapon *)GetGrenade();
    if (weapon)
        ResetAmmo(weapon, set->data[4]->value);
}
