// AI-assisted GR8E69 reconstruction. See docs/research/player-lifecycle.md.
// Frontline reference by kyleckroeger and contributors (CC0).
#include "CameraShake.h"
#include "Capsule.h"
#include "BoxSetters.h"
#include "HearingVolume.h"
#include "ParticleDef.h"
enum TLTResourceID { TLTResourceUnknown = 0 };
LevelFileContentsStruct_ *TLT_FindNextResourceByType(TLTResourceID, LevelFileContentsStruct_ *);
extern int g_bInMultiplayerMode;
void DebugMsg(const char *, ...);
#include "Screen.h"
#include "StringCRC.h"
#include <string.h>

class CWeaponFactory {
  public:
    CWeapon *CreateWeapon(int, ISceneNode *, int);
};

extern CWeaponFactory g_WeaponFactory;
extern float g_fScriptExplosionVelocityScaleOnPlayer, g_fScriptExplosionHeightScaleOnPlayer;
extern int g_cScreenWidth, g_cScreenHeight;
extern CSprite *g_pMGCrossHair;
extern unsigned char g_pMGCrossHairMem[];
void PlayBulletWhizBys(IMovingSceneNode *, CBullet *);
extern "C" void InitHud(CHeadsUpDisplay *) __asm__("Init__15CHeadsUpDisplay");
extern "C" CSprite *ConstructSprite(void *, const char *, CSprite::ESpriteLoadType)
    __asm__("__7CSpritePCcQ27CSprite15ESpriteLoadType");

static const char muzzleName[] __attribute__((section(".rodata.muzzle"), aligned(4))) = "Muzzle_puff_MG";

static inline void CreateMountedWeapon(CWeapon *&slot, int crc, CPlayerObject *player) {
    slot = g_WeaponFactory.CreateWeapon(crc, (ISceneNode *)player, 999);
    if (slot)
        slot->SetInfiniteAmo(true);
}

// Inferred: the owner is written through the display's own address.
static inline void AttachHud(CHeadsUpDisplay *display, CPlayerObject *owner) {
    *(CPlayerObject **)((char *)display + 0x840) = owner;
    InitHud(display);
}

// Inferred view; the same word is reached in src/triggers/RestartPlayer.cpp.
struct RestartFields {
    unsigned char unknown_0[0x1f10];
    int field_1f10;
};

void CPlayerObject::Init() {
    AttachHud(&hud, this);
    localBox = 0;
    worldBox = 0;
    field_1000 = -1;
    collisionId = (EClsnId)1;
    body = 0;
    weaponList = 0;
    field_d48 = 0;
    CVolCapsule &capsule = *(CVolCapsule *)localVolume;
    capsule.radius = 0.39f;
    field_270 = 1.1f;
    capsule.line = CLine3(CVector3(0.0f, 0.0f, 0.0f), CVector3(0.0f, 0.0f, field_270));
    ((IMovingSceneNode *)this)->Reset();
    ((CVolBox *)boxStorage)->SetBasis(CVector3(1.0f, 0.0f, 0.0f), CVector3(0.0f, 1.0f, 0.0f), CVector3(0.0f, 0.0f, 1.0f));
    ((CVolBox *)boxStorage)->SetWidth(0.75f);
    ((CVolBox *)boxStorage)->SetHeight(0.75f);
    ((CVolBox *)boxStorage)->SetDepth(0.6f);
    ((CVolBox *)boxStorage)->SetCenter(CVector3(0.25f, 0.7f, -0.1f));
    if (!g_bInMultiplayerMode) {
        LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)33, 0);
        while (resource) {
            AddPlayerWeapon(resource->entries[9]->value.integer);
            resource = TLT_FindNextResourceByType((TLTResourceID)33, resource);
        }
    }

    CreateMountedWeapon((CWeapon *&)field_e8c, 0x6d940664, this);
    CreateMountedWeapon((CWeapon *&)field_e90, 0x92062bd1, this);
    CreateMountedWeapon(turretWeapon, 0xa556e521, this);
    LevelFileContentsStruct_ *settings = TLT_FindNextResourceByType((TLTResourceID)25, 0);
    mmgMuzzleScale.Set(settings->entries[33]->value.scalar, settings->entries[34]->value.scalar,
                       settings->entries[35]->value.scalar);
    g_fScriptExplosionVelocityScaleOnPlayer = settings->entries[37]->value.scalar;
    g_fScriptExplosionHeightScaleOnPlayer = settings->entries[38]->value.scalar;
    field_fc4 = 1;
    mmgMuzzleParticle = GetStringCRC(muzzleName);
    field_e88 = 0;
    pathBits.bit26 = 0;
    flags.flag24 = 0;
    ((CHearingVolume *)((char *)this + 0xc60))->Init((IMovingSceneNode *)this, (EClsnId)8, 3.0f, 0.5f, PlayBulletWhizBys);
    g_cScreenWidth = CScreen::m_sWidth;
    g_cScreenHeight = CScreen::m_sHeight;
    flags.canCrouch = 1;
    flags.motionShake = 0;
    field_e10 = 0.0f;
    field_10c8 = 1.0f;
    pathBits.climbCleared = 0;
    script = 0;
    pathBits.crouching = 0;
    pathBits.crouched = 0;
    field_d50 = 0.0f;
    pathBits.bit19 = 0;
    pathBits.bit27 = 0;
    *(int *)unknown_1c84 = 0;
    pathBits.climbing = 0;
    pathBits.binoculars = 0;
    fov = 35.0f;
    pathBits.meleeImmune = 0;
    binocularOverlay = 0;
    flags.invincible = 0;
    flags.pitchWhileMounted = 1;
    mountedWeapon = 0;
    pathBits.bit11 = 0;
    pathBits.bit28 = 1;
    pathBits.mmgBlocked = 0;
    flags.hideWeapon = 0;
    flags.wielding = 0;
    fireDelay = 0;
    field_1130 = 0.0f;
    flags.fallingDamage = 1;
    field_1134 = 0.0f;
    field_112c = 0;
    field_1140 = 0;
    flags.flag27 = 1;
    targetFov = 15.19999886f;
    flags.triggerChecks = 1;
    flags.superAimMode = 0;
    field_1138 = 0.0f;
    field_113c = 0.0f;
    pathBits.noShells = 0;
    fovRate = 0.0f;
    fovMode = 0;
    field_d54 = 0.0f;
    peekBase = CVector3(0.0f, 0.0f, 0.0f);
    field_e58 = 0.0f;
    field_10c2 = 0;
    field_e5c = 0.0f;
    surfaceSound = 40;
    recoilYaw = 0.0f;
    recoilPitch = 0.0f;
    pathBits.peeking = 0;

    LevelFileContentsStruct_ *level = TLT_FindNextResourceByType((TLTResourceID)27, 0);
    if (level->entries[47]->value.integer)
        StartPlayerCrouched();
    float detonation = level->entries[50]->value.scalar;
    if (!(detonation <= 0.0f) && turretWeapon)
        turretWeapon->field_36c = detonation;
    pathBits.bit18 = 0;
    field_10c4 = 0.0f;
    flags.flag13 = 0;
    flags.flag12 = 0;
    flags.headingOverride = 0;
    thrownWeapon = 0;
    if (!g_bInMultiplayerMode) {
        int crc = level->entries[80]->value.integer;
        if (crc) {
            int count = level->entries[81]->value.integer;
            DebugMsg("Initializing player grenade CRC 0x%08x, start ammo %d\n", crc, count);
            thrownWeapon = g_WeaponFactory.CreateWeapon(crc, (ISceneNode *)this, count);
        } else {
            DebugMsg("Note: no player grenade for this level.\n");
        }
    }
    if (!g_pMGCrossHair) {
        LevelFileContentsStruct_ *display = TLT_FindNextResourceByType((TLTResourceID)25, 0);
        void *memory = g_pMGCrossHairMem;
        g_pMGCrossHair = memory ? ConstructSprite(memory, display->entries[12]->value.text, CSprite::SpriteLoadUnknown1) : 0;
    }
    mountedCrosshair = g_pMGCrossHair;
    if (!flashSprite)
        flashSprite = new ("source/object/player.cpp:695") CSprite("data\\MuzzleFlash.gsh", CSprite::SpriteLoadUnknown1);

    playerIndex = 0;
    viewWord = 0;
    *(short *)((char *)this + 0x1c70) = 0;
    currentWeapon = 0;
    field_10d0 = -1;
    strcpy(name, "Player");
    lookatTrigger = 0;
    lookatAngle = 0.0f;
    lookatValue = 0.0f;
    field_10b4 = 0.0f;
    *(float *)unknown_10b8 = 0.0f;
    cameraPitchUnhinged = 0;
    lookAt.Disable();
    ((RestartFields *)this)->field_1f10 = -1;
    if (g_bInMultiplayerMode)
        ((TargetFind *)((char *)this + 0x1d30))->Enable(this);
}
