// AI-assisted GR8E69 reconstruction. See docs/research/player-lifecycle.md.
// Frontline reference by kyleckroeger and contributors (CC0).
#ifdef DECOMP_COMPARE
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

void CPlayerObject::Init() {
    *(CPlayerObject **)((char *)this + 0x1c50) = this;
    InitHud(&hud);
    field_1000 = -1;
    collisionId = (EClsnId)1;
    field_d48 = 0;
    localBox = 0;
    worldBox = 0;
    body = 0;
    weaponList = 0;
    CVolCapsule &capsule = *(CVolCapsule *)localVolume;
    capsule.radius = 0.39f;
    field_270 = 1.1f;
    capsule.line = CLine3(CVector3(0.0f, 0.0f, 0.0f), CVector3(0.0f, 0.0f, field_270));
    ((IMovingSceneNode *)this)->Reset();
    CVolBox &box = *(CVolBox *)boxStorage;
    box.SetBasis(CVector3(1.0f, 0.0f, 0.0f), CVector3(0.0f, 1.0f, 0.0f), CVector3(0.0f, 0.0f, 1.0f));
    box.SetWidth(0.75f);
    box.SetDepth(0.6f);
    box.SetHeight(0.75f);
    box.SetCenter(CVector3(0.25f, 0.7f, -0.1f));
    if (!g_bInMultiplayerMode) {
        LevelFileContentsStruct_ *resource = 0;
        while ((resource = TLT_FindNextResourceByType((TLTResourceID)33, resource)) != 0)
            AddPlayerWeapon(resource->entries[9]->value.integer);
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
    script = 0;
    flags.canCrouch = 1;
    flags.motionShake = 0;
    flags.invincible = 0;
    flags.pitchWhileMounted = 1;
    flags.hideWeapon = 0;
    flags.wielding = 0;
    flags.fallingDamage = 1;
    flags.flag27 = 1;
    flags.triggerChecks = 1;
    flags.superAimMode = 0;
    pathFlags &= 0xf616ffff;
    pathBits.meleeImmune = 0;
    pathBits.bit11 = 0;
    pathBits.bit28 = 1;
    pathBits.mmgBlocked = 0;
    pathBits.noShells = 0;
    fov = 35.0f;
    targetFov = 15.19999886f;
    field_10c8 = 1.0f;
    *(int *)unknown_1c84 = 0;
    binocularOverlay = 0;
    mountedWeapon = 0;
    fireDelay = 0;
    field_112c = field_1140 = 0;
    field_e10 = field_d50 = 0.0f;
    field_1130 = field_1134 = field_1138 = field_113c = 0.0f;
    fovRate = 0.0f;
    fovMode = 0;
    peekBase = CVector3(0.0f, 0.0f, 0.0f);
    field_d54 = 0.0f;
    field_10c2 = 0;
    field_e58 = field_e5c = 0.0f;
    recoilYaw = recoilPitch = 0.0f;
    surfaceSound = 40;
    pathBits.peeking = 0;

    LevelFileContentsStruct_ *level = TLT_FindNextResourceByType((TLTResourceID)27, 0);
    if (level->entries[47]->value.integer)
        StartPlayerCrouched();
    float detonation = level->entries[50]->value.scalar;
    if (!(detonation <= 0.0f) && turretWeapon)
        turretWeapon->field_36c = detonation;
    flags.flag13 = flags.flag12 = 0;
    pathBits.bit18 = 0;
    flags.headingOverride = 0;
    field_10c4 = 0.0f;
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
        settings = TLT_FindNextResourceByType((TLTResourceID)25, 0);
        void *memory = g_pMGCrossHairMem;
        g_pMGCrossHair = memory ? ConstructSprite(memory, settings->entries[12]->value.text, CSprite::SpriteLoadUnknown1) : 0;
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
    cameraPitchUnhinged = 0;
    lookatTrigger = 0;
    *(float *)unknown_10b8 = 0.0f;
    lookatAngle = lookatValue = field_10b4 = 0.0f;
    lookAt.Disable();
    *(int *)((char *)this + 0x1f10) = -1;
    if (g_bInMultiplayerMode)
        ((TargetFind *)((char *)this + 0x1d30))->Enable(this);
}
#endif
