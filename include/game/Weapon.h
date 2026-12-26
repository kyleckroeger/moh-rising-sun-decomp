// AI-assisted reconstruction from GR8E69; see docs/Weapons.md.
#ifndef GAME_WEAPON_H
#define GAME_WEAPON_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "CVector3.h"
#include "SceneObjects.h"
#include "ObjCreateDummy.h"
#include "../game-containers/EALAResource.h"

namespace EALA { namespace Character { class State; } }

// Observed fields of the weapon's property record; not a complete layout.
class CSprite;
struct WeaponProperties_struct {
    int crc;          // +0x00; passed to CreateDumpObject by DropMPDumpObject.
    short clipSize;   // +0x04; compared by BIFunc_PlayerWeaponInfo selector 4.
    short refireRate; // +0x06
    float bulletSpeedScale; // +0x08; scales the bullet weight in GetBulletSpeed.
    short bulletIndex; // +0x0c; index into the bullet factory's tables.
    short projectile; // +0x0e; nonzero for projectile weapons.
    short bulletsPerShot; // +0x10; FireBullet loop bound.
    short infoValue1; // +0x12; returned for EWeaponInfo 1; caps the reserve in AddAmo.
    char modelName[0x34 - 0x14]; // +0x14; loaded by LoadWeaponObjects.
    void *model;      // +0x34; copied to the static object by Init.
    char iconName[0x58 - 0x38]; // +0x38; loaded by LoadWeaponGUISprites.
    CSprite *icon;    // +0x58
    float turretSpread; // +0x5c; passed to AdjustAim by FireAllTurret01s.
    short soundType;  // +0x60; returned by GetWeaponSoundType.
    short field_62;   // Nonzero selects alternate grenade-catching side bounds.
    float noise;      // +0x64; passed to MakeNoise after a successful shot.
    short weaponType; // +0x68; returned by the weapon-type built-ins; orders the player's weapon ring.
};

typedef WeaponProperties_struct WeaponProperties;

// Original enum tag; its members are unknown.
enum EWeaponShootType { WeaponShootTypeUnknown = 0 };

// Original enum tag; selector names are descriptive.
enum EWeaponInfo { WeaponInfo0 = 0, WeaponInfo1 = 1, WeaponInfo2 = 2 };

// The one definition of CWeapon. The methods are from the symbol table and the virtuals follow the table at its
// original address; member names are inferred unless a string or built-in names them.
class CWeapon : public CStaticObject {
  public:
    unsigned char unknown_2f0[0x300 - 0x2f0];
    WeaponProperties *properties; // +0x300
    EALA::Resource::Pointer<EALA::Character::State> state; // +0x304
    int crc;          // +0x308; weapon name CRC.
    short reserveAmmo; // +0x30c
    short loadedAmmo; // +0x30e; rounds in the clip, returned for EWeaponInfo 0.
    float field_310;            // +0x310; time until the next shot.
    EWeaponShootType shootType; // +0x314
    float shootValue;           // +0x318
    int bulletClass;            // +0x31c; chosen from the holder's collision id.
    int weaponClass; // +0x320; returned by BIFunc_PlayerGetWeaponClass.
    float shootValue2;          // +0x324; Shoot keeps it when passed -1.
    unsigned char unknown_328[0x330 - 0x328];
    CVector3 direction;         // +0x330; set for a mounted gun by SetPlayersMountedMGPositions.
    CVector3 position;          // +0x340; returned by GetPosition.
    unsigned int reloading : 1; // +0x350, bit 31: cleared by BIFunc_PlayerClearReloading.
    unsigned int field_30 : 1;
    unsigned int forceProximityUpdate : 1; // Bit 29; tested by BeginUpdate.
    unsigned int infiniteAmmo : 1;         // Bit 28; a reload fills the clip without using the reserve.
    unsigned int field_27 : 1;
    unsigned int muzzleFlashStatus : 1;    // Bit 26; returned by GetMuzzleFlashStatus.
    unsigned int muzzlePuff : 1;           // Bit 25; CreateMuzzlePuff does nothing while clear.
    unsigned int field_24 : 1;
    unsigned int unknown_low : 24;
    float field_354;            // +0x354
    float field_358;            // +0x358
    float field_35c;            // +0x35c; a random angle while the muzzle flash shows.
    void *muzzleFlash; // +0x360
    float field_364;            // +0x364; from the level resource record.
    int field_368;              // +0x368; from the level resource record.
    float field_36c;            // +0x36c
    ISceneNode *holder; // +0x370
    BSGO_Dummy trigger; // +0x374
    void *operator new(unsigned int, void *storage) { return storage; }
    CWeapon();
    virtual ~CWeapon();
    enum { EntryOffset = 0x38 }; // The IGameObject base, which the pool hands out.
    void Init(int, WeaponProperties_struct *, ISceneNode *, short);
    void RegisterWithAI();
    int SupportsCoverpointBehavior();
    int SupportsGrenadeResponseBehavior();
    void Shutdown();
    void *GetBulletSprite() const;
    void AddAmo(short);
    void FireBullet();
    void SetAmmo(unsigned int, unsigned int);
    void Empty();
    virtual void BeginUpdate(float);
    virtual void Draw(CDrawContext &);
    float GetBulletSpeed() const;
    int GetWeaponSoundType() const;
    int GetClass() const { return weaponClass; }
    void SetInfiniteAmo(bool);
    // CanFire, SetFireDirection, SetFirePosition and ClearFireTimer are inferred. weapon.cpp's pool ends with the constants
    // of four dropped inlines around GetPosition's: 0, 1, 1, (1), 0. A 1 is what copying a vector needs. Callers such as
    // PlayerCommit.cpp and BotStrafeEnemy.cpp write the same code out, and matched with calls to these. The names, and which
    // 0 belongs to which function, are guesses. Use them when those files are whole.
#ifdef GAME_WHOLE_FILE
    bool CanFire() const { return field_310 <= 0.0f; }
#endif
    void Update(float, bool);
    void ConfigMuzzleFlash();
    unsigned int GetMuzzleFlashStatus();
    void CreateMuzzlePuff(int, const CMatrix &);
#ifdef GAME_WHOLE_FILE
    void SetFireDirection(const CVector3 &v) { direction = v; }
    void SetFirePosition(const CVector3 &v) { position = v; }
    virtual CWeapon *AsWeaponObject() { return this; }
    virtual void GetPosition(CVector3 &v) const { v = position; }
    void ClearFireTimer() { field_310 = 0.0f; }
#else
    virtual CWeapon *AsWeaponObject();
    virtual void GetPosition(CVector3 &) const;
#endif
    void StartReloading();
    void ReloadSingle();
    void DoneReloading();
    void Shoot(EWeaponShootType, float, float);
};

typedef char CWeaponSizeCheck[sizeof(CWeapon) == 0x3b0 ? 1 : -1];

int GetWeaponInfoHelper(CWeapon *, EWeaponInfo);

#endif
