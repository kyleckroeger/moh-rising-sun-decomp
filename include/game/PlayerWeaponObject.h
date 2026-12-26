// AI-assisted reconstruction from GR8E69; see docs/Weapons.md. CPlayerWeaponObject: the weapon in the player's hands, an
// animated object that draws and moves the CWeapon behind it. Method names, parameter types and slot order come from the
// symbols and the original table; return types and member names are descriptive unless a comment says so.
#ifndef GAME_PLAYER_WEAPON_OBJECT_H
#define GAME_PLAYER_WEAPON_OBJECT_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "AnimObject.h"
#include "SceneObjects.h"
#include "Weapon.h"
#include "Sprite.h"
class CPlayerObject;
struct LevelFileContentsStruct_;

// The animation types a fragment sees; whole files that read the containers have the real ones.
namespace EAGLAnim { class Skeleton; }
namespace EALA {
class Task;
namespace Character {
#ifndef GAME_ANIMATION_TYPES
class Skeleton {
  public:
    class Partition;
    int FindJoint(const char *) const;
};
class AimModifier {
  public:
    void Init(const EAGLAnim::Skeleton *, float, float, int, int, int);
    void SetEnabled(bool);
};
#endif
}
}

class CPlayerWeaponObject : public CAnimObject {
  public:
    // Original nested enum tag; member names are descriptive.
    enum Partition { PartitionDefault = 0, PartitionAlternate = 1 };
    CPlayerWeaponObject();
    virtual ~CPlayerWeaponObject();
    void FreeAimOverlay();
    void FreeCrosshair();
    void Init(int, int, CPlayerObject *);
    virtual void Shutdown();
    void UpdateMuzzleFlash();
    void UpdateWeaponTransforms();
    virtual void BeginUpdate(float);
    virtual void AttemptUpdate(float);
    virtual void CommitUpdate();
    virtual void Draw(CDrawContext &);
    static void DrawWeapon(CDrawContext &, void **);
    bool IsSelectable() const;
    void Shoot(EWeaponShootType, int);
    void DoneReloading();
    void AddAmo(int);
    void SetAmmo(unsigned int, unsigned int);
    virtual unsigned int IsDrawEnabled() const;
    int GetBulletEmitterMatrix();
    void CreateEjectedShell(int);
    void SetAnimFolder(const char *);
    void SetWeaponName(const char *);
    virtual void Destroy();
    virtual int SetAnimationState(const char *, int);
    virtual int SetAnimationState(const char *, EALA::Task *);
    int SetAnimationState(const char *, int, Partition);
    void InitProperties(LevelFileContentsStruct_ *);
#ifdef GAME_WHOLE_FILE
    virtual void Init() { CAnimObject::Init(); }
    void SetDrawDelay(int delay) { state = delay; }
    virtual CPlayerWeaponObject *AsPlayerWeaponObject() { return this; }
    virtual const CPlayerWeaponObject *AsPlayerWeaponObject() const { return this; }
    // Inferred: the class table's file keeps a 1.0f of each of three more inlines behind the constants of GetSlot. The
    // fourth words of three vectors give them.
    void SetModelOffset(const CVector3 &v) { modelOffset = v; }
    void SetModelRotation(const CVector3 &v) { modelRotation = v; }
    void SetModelScale(const CVector3 &v) { modelScale = v; }
#else
    virtual void Init();
    void SetDrawDelay(int);
    virtual CPlayerWeaponObject *AsPlayerWeaponObject();
    virtual const CPlayerWeaponObject *AsPlayerWeaponObject() const;
#endif

    static CPlayerWeaponObject *m_pPlayerWeaponFirst;
    static EALA::Character::Skeleton::Partition m_partitionT11Hopper;

    CPlayerWeaponObject *previous; // +0x2e0
    CPlayerWeaponObject *next; // +0x2e4
    CPlayerObject *player; // +0x2e8
    CWeapon *weapon; // +0x2ec
    CSprite *aimOverlay;   // +0x2f0
    CSprite *crosshair;    // +0x2f4
    CStaticObject *muzzleFlash; // +0x2f8
    unsigned char unknown_2fc[4];
    CheckedMatrix muzzleMatrix; // +0x300
    // The names from here to lastReserve follow Frontline's members of the same use.
    CVector3 modelOffset, modelRotation, modelScale; // +0x340; from the weapon's record.
    CVector3 flashPosition; // +0x370; cleared by Init.
    float fovScale;      // +0x380; degrees of the weapon's own field of view for each unit of the player's.
    float zoomFov;       // +0x384
    float zoomTurnScale; // +0x388
    float recoilYaw;   // +0x38c; added to the player's by FireMyWeapon.
    float recoilPitch; // +0x390
    float recoilRecovery; // +0x394
    float flashScale;    // +0x398
    float flashAngle;    // +0x39c; the muzzle flash's roll in radians.
    int flashEffect;     // +0x3a0; a particle effect's name CRC, or zero for the common one.
    int field_3a4;
    int muzzleJoint;   // +0x3a8; the "jo_fire" joint found by GetBulletEmitterMatrix.
    int zoomType;      // +0x3ac; 3 under the zoom cheat.
    int state;       // +0x3b0; set to 3 by BIFunc_AddPlayerAmmo, stored by SetDrawDelay.
    char weaponName[0x3d2 - 0x3b4]; // +0x3b4; set by SetWeaponName (extent unknown).
    char name[0x3f0 - 0x3d2]; // +0x3d2; animation folder name (extent unknown).
    union {
        unsigned int flags; // +0x3f0; bit 29 set by BIFunc_AddPlayerAmmo before DoneReloading.
        struct {
            unsigned int aiming : 1;
            unsigned int visible : 1; // Bit 30; cleared when the player dies. Name inferred.
            unsigned int enabled : 1; // Bit 29; SetWeaponEnable. Name inferred.
            unsigned int hasMuzzleFlash : 1;
        };
    };
    int lastReserve;   // +0x3f4; follows the weapon's reserve ammunition outside multiplayer.
};
// The factory allocates more: InitProperties builds up to two sprites from +0x400 on.
typedef char PlayerWeaponObjectSizeCheck[sizeof(CPlayerWeaponObject) == 0x3f8 ? 1 : -1];
#endif
