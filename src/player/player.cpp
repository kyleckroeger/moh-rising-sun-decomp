// player.cpp: CPlayerObject. Its movement, camera, weapons, damage, death and respawn, the mounted machine gun, and the
// aim, look-at and target helpers nested in it.
// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic reference. See docs/PlayerObject.md,
// docs/CameraShake.md and docs/Paths.md.
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "ISceneNode.h"
#include "Sphere.h"
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "VolFrustum.h"
#include "SoldierHands.h"
#include "CRC.h"
#include "PlayerObject.h"
#include "../game-containers/TargetTypes.h"
#include "AIBot.h"
#include "AIDoodad.h"
#include "AISplinePath.h"
#include "AITargeting.h"
#include "AnimObjectFactory.h"
#include "BasisRotation.h"
#include "Box.h"
#include "BSGameObject.h"
#include "BSGameObjects.h"
#include "Bullet.h"
#include "BulletFactory.h"
#include "Camera.h"
#include "Capsule.h"
#include "CDBObject.h"
#include "CLine3.h"
#include "CollisionConstraints.h"
#include "DrawContext.h"
#include "EAGLViewPort.h"
#include "Fiber.h"
#include "GameSettings.h"
#include "HearingVolume.h"
#include "HitByBulletInfo.h"
#include "MathFun.h"
#include "MatrixProduct.h"
#include "Moh3SoundEvents.h"
#include "MPWeaponSet.h"
#include "ObjCreate.h"
#include "ObjCreateLists.h"
#include "Objectives.h"
#include "ObserverTypes.h"
#include "ParticleDef.h"
#include "PlayerMatrixInit.h"
#include "SceneNode.h"
#include "SceneObjectDraw.h"
#include "SceneObjects.h"
#include "Screen.h"
#include "ScriptRuntime.h"
#include "ScriptTimers.h"
#include "Shell.h"
#include "SoundControls.h"
#include "Sprite.h"
#include "Thrown.h"
#include "Toilet.h"
#include "TriggerObject.h"
#include "Viewport.h"
#include "Volume.h"
#include "Weapon.h"
#include "WeaponFactory.h"
#include <algorithm>
#include <string.h>
#include <stdio.h>

float MathFunRandomReal(float, float);
void DebugMsg(const char *, ...);
void PlayBulletWhizBys(IMovingSceneNode *, CBullet *);
extern int g_bMPEndLevel;
void RestartPlayer(CPlayerObject *, bool, unsigned char);
int BSObjectTriggerEvent(BSObject *, unsigned short, void *, BSObject *, bool);
extern int g_levelWeaponSetID;
extern CStaticObject *g_pStaticObjectMuzzleFlashNPC;
extern "C" double fabs(double);
extern "C" float cosf(float);
extern "C" float acosf(float);
extern "C" float powf(float, float);
float MathFunAtan2F(float, float);
void SlowMOH_Start(float, float, float, float, BSObject *);
void TriggerActivateMessages(BSGO_Basic *, bool);
void DisplayHint();
extern int g_bInMultiplayerMode, g_bCoopMultiplayer;
float MathFunRandomRealSigned(float, float);
DumpObject *HitDumpObject(CStaticObject *, PickupInfo *);
int BSSendMessage(unsigned short, BSObject *, TriggerObject *, BSObject *, void *);
void *BSEventGetEventMemoryBlock(unsigned int);
extern int g_bTeamDM;
extern "C" float sqrtf(float);
extern int g_NumPlayers;
int SearchForClosestMachineGun(ISceneNode *, float);
extern "C" float atan2f(float, float);
void MakeNoise(ISceneNode *, int, float, int);
CThrownObject *CreateSpecialThrownObject(TriggerObject *, int, int);
extern CCamera g_camera;
extern "C" float asinf(float);
extern "C" int sprintf(char *, const char *, ...);
extern int g_NumBotsCreated;

static int RESPAWN_FIRE_DELAY = 0;
float MP_SPEED_SCALE = 1.2f;
float PHYS_JUMPSPEED = 0.0648815483f;
float PHYS_RUNSPEED = 0.066733405f;
static float PHYS_STRAFESPEED = PHYS_RUNSPEED;
static float PHYS_TURNSPEED = 0.04f;
static float PHYS_UPDOWN_PERCENT = 0.4f;
static float MMG_TURNSPEED = 0.03f;
static float MIN_ANG_VEL_Z = -0.05f;
static float MAX_ANG_VEL_Z = 0.05f;
static float SPIN_THRESHOLD = 127.0f;
static float SPIN_PUSH = 0.00062f;
static float ACCUM_PUSH = 0.0f;
static CVector3 CAMERA_STAND_OFFSET __attribute__((aligned(16))) = CVector3(0.0f, 0.0f, 1.2f);
static CVector3 CAMERA_CROUCH_OFFSET __attribute__((aligned(16))) = CVector3(0.0f, 0.0f, 0.1f);
static CVector3 THIRD_PERSON_CAMERA_OFFSET __attribute__((aligned(16))) = CVector3(0.0f, -1.75f, 0.4f);
static CVector3 g_CameraOffset __attribute__((aligned(16))) = CVector3(0.0f, 0.0f, 1.2f);
static float g_MPAnimMeshZOffset = -0.4f;
static float WALK_TO_RUN_TRANSITION = PHYS_RUNSPEED * 0.8f;
static float STAND_TO_WALK_TRANSITION = PHYS_RUNSPEED * 0.1f;
static float PLAYERS_VELOCITY_SOUND_RATE = PHYS_RUNSPEED * 0.88f;
float g_fScriptExplosionVelocityScaleOnPlayer, g_fScriptExplosionHeightScaleOnPlayer;
static CScreen *g_pScreen = 0;
static int g_cScreenWidth = 0;
static int g_cScreenHeight = 0;
static CCamera *g_pCamera = 0;
static unsigned char g_pMGCrossHairMem[36];
static CSprite *g_pMGCrossHair;

static inline void BuildPlayerView(CPlayerObject &player) {
    player.cameraMatrix.BuildTrans(player.cameraOffset);
    if (!player.pathBits.mmgBlocked || player.flags.pitchWhileMounted)
        RotatePitch(player.cameraMatrix, player.pitch + player.field_284);
    else
        RotatePitch(player.cameraMatrix, player.field_284);
}

// Stand-ins: the RemovedFunctions in this file and in PlayerObject.h. Proven: the original's constant pool holds their
// constants at these places, and no surviving function uses them. A function never repeats a constant, so each repetition
// starts another function. The bodies and the split are guessed.
static bool RemovedFunction1(float x) { return x == 140.0f; }

extern const float DEFAULT_FOV = 35.0f;

void *CPlayerObject::operator new(unsigned int size) { return DWI_alloc("source/object/player.cpp:325", size, 1024); }

void CPlayerObject::operator delete(void *memory) { DWI_free(memory); }

float TurnRateToTurnRateMultiplier(float rate) {
    if (rate < 0.5f) {
        rate *= 2.0f;
        rate = rate * 0.5f + 0.5f;
    } else {
        rate = (rate - 0.5f) * 2.0f;
        rate = rate * 1.5f + 1.0f;
    }
    return rate;
}

CPlayerObject::CPlayerObject() : constraints(this), flashSprite(0), mountedCrosshair(0) {
    flags.mmgRotateWithMech = 0;
    thrownWeapon = 0;
    mmgBase = 0;
    lookatTrigger = 0;
    flags.mmgFreeDown = 0;
    lookatAngle = 0.0f;
    lookatValue = 0.0f;
    field_d48 = 0;
}

int CPlayerObject::CanPlayerSwitchWeapon() {
    CPlayerWeaponObject *weapon = weaponList;
    do {
        if (weapon->IsSelectable() && weapon != currentWeapon) return 1;
        weapon = weapon->next;
    } while (weapon != weaponList);
    return 0;
}

void CPlayerObject::HandleLookatTrigger(BSObject *trigger, float degrees, float value) {
    if (trigger) {
        lookatTrigger = trigger;
        lookatAngle = degrees * 0.0174532942f;
        lookatValue = value;
    } else {
        lookatTrigger = trigger;
        lookatValue = lookatAngle = 0.0f;
    }
}

int CPlayerObject::SetWeaponEnable(int slot, bool enable) {
    if (weaponMap.find(slot) != weaponMap.end()) {
        weaponMap[slot]->enabled = enable;
        return 1;
    }
    return 0;
}

static inline void CreateMountedWeapon(CWeapon *&slot, int crc, CPlayerObject *player) {
    slot = g_WeaponFactory.CreateWeapon(crc, (ISceneNode *)player, 999);
    if (slot)
        slot->SetInfiniteAmo(true);
}

// Inferred: the owner is written through the display's own address.
static inline void AttachHud(CHeadsUpDisplay *display, CPlayerObject *owner) {
    display->player = owner;
    display->Init();
}

void CPlayerObject::Init() {
    AttachHud(&hud, this);
    localBox = 0;
    worldBox = 0;
    field_1000 = -1;
    collisionId = (EClsnId)1;
    body = 0;
    weaponList = 0;
    field_d48 = 0;
    CVolCapsule &capsule = localCapsule;
    capsule.radius = 0.39f;
    field_270 = 1.1f;
    capsule.line = CLine3(CVector3(0.0f, 0.0f, 0.0f), CVector3(0.0f, 0.0f, field_270));
    ((IMovingSceneNode *)this)->Reset();
    localBoxVolume.SetBasis(CVector3(1.0f, 0.0f, 0.0f), CVector3(0.0f, 1.0f, 0.0f), CVector3(0.0f, 0.0f, 1.0f));
    localBoxVolume.SetWidth(0.75f);
    localBoxVolume.SetHeight(1.5f);
    localBoxVolume.SetDepth(0.6f);
    localBoxVolume.SetCenter(CVector3(0.25f, 0.7f, -0.1f));
    if (!g_bInMultiplayerMode) {
        LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)33, 0);
        while (resource) {
            AddPlayerWeapon(resource->data[9]->value);
            resource = TLT_FindNextResourceByType((TLTResourceID)33, resource);
        }
    }

    CreateMountedWeapon((CWeapon *&)field_e8c, 0x6d940664, this);
    CreateMountedWeapon((CWeapon *&)field_e90, 0x92062bd1, this);
    CreateMountedWeapon(turretWeapon, 0xa556e521, this);
    LevelFileContentsStruct_ *settings = TLT_FindNextResourceByType((TLTResourceID)25, 0);
    mmgMuzzleScale.Set(settings->data[33]->scalar, settings->data[34]->scalar,
                       settings->data[35]->scalar);
    g_fScriptExplosionVelocityScaleOnPlayer = settings->data[37]->scalar;
    g_fScriptExplosionHeightScaleOnPlayer = settings->data[38]->scalar;
    field_fc4 = 1;
    mmgMuzzleParticle = GetStringCRC("Muzzle_puff_MG");
    field_e88 = 0;
    pathBits.bit26 = 0;
    flags.flag24 = 0;
    hearing.Init(this, (EClsnId)8, 3.0f, 0.5f, PlayBulletWhizBys);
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
    field_1c84 = 0;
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
    spawnProtectTime = 0.0f;
    peekBase = CVector3(0.0f, 0.0f, 0.0f);
    field_e58 = 0.0f;
    field_10c2 = 0;
    field_e5c = 0.0f;
    surfaceSound = 40;
    recoilYaw = 0.0f;
    recoilPitch = 0.0f;
    pathBits.peeking = 0;

    LevelFileContentsStruct_ *level = TLT_FindNextResourceByType((TLTResourceID)27, 0);
    if (level->data[47]->value)
        StartPlayerCrouched();
    float detonation = level->data[50]->scalar;
    if (detonation > 0.0f && turretWeapon)
        turretWeapon->field_36c = detonation;
    pathBits.bit18 = 0;
    field_10c4 = 0.0f;
    flags.flag13 = 0;
    flags.flag12 = 0;
    flags.headingOverride = 0;
    thrownWeapon = 0;
    if (!g_bInMultiplayerMode) {
        int crc = level->data[80]->value;
        if (crc) {
            int count = level->data[81]->value;
            DebugMsg("Initializing player grenade CRC 0x%08x, start ammo %d\n", crc, count);
            thrownWeapon = g_WeaponFactory.CreateWeapon(crc, (ISceneNode *)this, count);
        } else {
            DebugMsg("Note: no player grenade for this level.\n");
        }
    }
    if (!g_pMGCrossHair) {
        LevelFileContentsStruct_ *display = TLT_FindNextResourceByType((TLTResourceID)25, 0);
        g_pMGCrossHair = ::new ((void *)g_pMGCrossHairMem) CSprite(display->data[12]->text, CSprite::SpriteLoadUnknown1);
    }
    mountedCrosshair = g_pMGCrossHair;
    if (!flashSprite)
        flashSprite = new ("source/object/player.cpp:695") CSprite("data\\MuzzleFlash.gsh", CSprite::SpriteLoadUnknown1);

    playerIndex = 0;
    viewWord = 0;
    field_1c70 = 0;
    currentWeapon = 0;
    field_10d0 = -1;
    strcpy(name, "Player");
    lookatTrigger = 0;
    lookatAngle = 0.0f;
    lookatValue = 0.0f;
    field_10b4 = 0.0f;
    field_10b8 = 0.0f;
    cameraPitchUnhinged = 0;
    lookAt.Disable();
    field_1f10 = -1;
    if (g_bInMultiplayerMode)
        targetFind.Enable(this);
}

void CPlayerObject::Respawn() {
    if (g_bMPEndLevel) return;
    int none = -1;
    SetHealthMax();
    collisionId = (EClsnId)1;
    localCapsule.radius = 0.39f;
    field_1000 = none;
    localBox = 0;
    worldBox = 0;
    field_270 = 1.1f;
    localCapsule.line = CLine3(CVector3(0.0f, 0.0f, 0.0f), CVector3(0.0f, 0.0f, field_270));
    localBoxVolume.SetBasis(CVector3(1.0f, 0.0f, 0.0f), CVector3(0.0f, 1.0f, 0.0f), CVector3(0.0f, 0.0f, 1.0f));
    localBoxVolume.SetWidth(0.75f);
    localBoxVolume.SetHeight(1.5f);
    localBoxVolume.SetDepth(0.6f);
    localBoxVolume.SetCenter(CVector3(0.25f, 0.7f, -0.1f));
    CPlayerWeaponObject *previous = currentWeapon;
    fireDelay = RESPAWN_FIRE_DELAY;
    pathBits.climbCleared = 0;
    pathBits.bit26 = 0;
    flags.motionShake = 0;
    pathBits.meleeImmune = 0;
    field_e88 = 0;
    pathBits.crouching = 0;
    pathBits.bit11 = 0;
    flags.canCrouch = 1;
    currentWeapon = 0;
    flags.flag24 = 0;
    flags.pitchWhileMounted = 1;
    flags.hideWeapon = 0;
    pathBits.climbing = 0;
    pathBits.bit19 = 0;
    flags.wielding = 0;
    pathBits.crouched = 0;
    flags.triggerChecks = 1;
    flags.flag27 = 1;
    flags.fallingDamage = 1;
    pathBits.bit28 = 1;
    flags.superAimMode = 0;
    pathBits.mmgBlocked = 0;
    fov = 35.0f;
    field_e10 = 0.0f;
    field_10c8 = 1.0f;
    field_d50 = 0.0f;
    targetFov = 35.0f;
    mountedWeapon = 0;
    field_112c = 0;
    pathBits.noShells = 0;
    field_1130 = 0.0f;
    field_1134 = 0.0f;
    field_1138 = 0.0f;
    field_113c = 0.0f;
    field_1140 = 0;
    fovRate = 0.0f;
    peekBase = CVector3(0.0f, 0.0f, 0.0f);
    pathBits.peeking = 0;
    pathBits.bit18 = 0;
    flags.flag13 = 0;
    flags.flag12 = 0;
    flags.invincible = 0;
    field_e58 = 0.0f;
    field_e5c = 0.0f;
    field_10c2 = 0;
    flags.headingOverride = 0;
    recoilYaw = 0.0f;
    recoilPitch = 0.0f;
    surfaceSound = 40;
    field_10d0 = none;
    field_10c4 = 0.0f;
    pitch = 0.0f;
    g_inputMgr.SetBlockVibrations(false, playerIndex);
    SMPPlayerSlot *slots = g_GameSettings.profile->players;
    SMPPlayerData *data = &slots[playerIndex].data;
    InitMultiplayer(data, true);
    if (previous && currentWeapon != previous) CycleWeapon(1, previous->weapon->crc);
    RestartPlayer(this, false, data->restartIndex);
    BSObjectTriggerEvent(script, 132, 0, 0, false);
    spawnProtectTime = 119.879990f;
}

struct BSObjectOwnerView { unsigned char unknown_0[32]; BSGO_Basic *object; };

// A counted table in a level resource. Field names are descriptive.
struct LevelIntTable {
    int unknown_0;
    int count;
    int values[1]; // count entries.
};

struct LevelShortTable {
    unsigned char unknown_0[10];
    short value;
};

struct LevelWeaponSet {
    unsigned char unknown_0[4];
    LevelIntTable *grenade;     // +0x04; values[0] is the grenade CRC.
    LevelIntTable *weapons;     // +0x08
    LevelIntTable *selectable;  // +0x0c
    LevelIntTable *grenadeAmmo; // +0x10
    LevelIntTable *ammo;        // +0x14
};

struct LevelBodyTable {
    LevelIntTable *bodies; // +0x00
};

#define WEAPON_SET(resource) (*(LevelWeaponSet **)((char *)(resource) + 8))

void CPlayerObject::InitMultiplayer(SMPPlayerData *data, bool respawn) {
    char team = data->restartIndex;
    aiObject->team = team;
    if (respawn) {
        LevelFileContentsStruct_ *resource = TLT_FindNextResourceByTypeAndVal((TLTResourceID)13, 0, g_levelWeaponSetID, 0);
        int count = WEAPON_SET(resource)->weapons->count;
        if (thrownWeapon) {
            thrownWeapon->Empty();
            thrownWeapon->AddAmo(((LevelShortTable *)WEAPON_SET(resource)->grenadeAmmo)->value);
            thrownWeapon->DoneReloading();
        }
        for (int i = 0; i < count; i++) {
            int crc = WEAPON_SET(resource)->weapons->values[i];
            CPlayerWeaponObject *object = (*weaponMap.find(crc)).second;
            object->weapon->Empty();
            object->AddAmo(WEAPON_SET(resource)->ammo->values[i]);
            object->DoneReloading();
            int selectable = WEAPON_SET(resource)->selectable->values[i];
            if (selectable == 1) object->enabled = selectable;
            else {
                int disabled = 0;
                object->enabled = disabled;
            }
        }
        int slot = 0;
        for (WeaponMap::iterator it = weaponMap.begin(); it != weaponMap.end(); ++it) {
            body->AddWeapon(slot, (*it).second->weapon->crc, 999);
        slot++;
        }
        return;
    }
    char *playerName = name;
    strncpy(playerName, data->name, 10);
    char *end = playerName;
    int last = 10;
    int nul = 0;
    do {
        name[last] = nul;
        last--;
    } while (last >= 0 && (end[last] == ' ' || end[last] == 0));
    teamWord = (char)data->restartIndex;
    if (!body) {
        LevelFileContentsStruct_ *bodies = TLT_FindNextResourceByType((TLTResourceID)12, 0);
        CAnimatedPlayer *animated = (CAnimatedPlayer *)g_AnimObjFactory.AllocateObject(((LevelBodyTable *)WEAPON_SET(bodies))->bodies->values[(int)data->bodyIndex], (EObjectClass)3);
        body = animated;
        ((CAnimObject *)animated)->SetScript(script);
        body->SetPlayer(this);
        g_scene.Add(*body, 0);
        *(int *)((char *)((BSObjectOwnerView *)script)->object->GetScriptData() + 28) = (int)body;
        body->flagTeam = teamWord;
    }
    LevelFileContentsStruct_ *resource = TLT_FindNextResourceByTypeAndVal((TLTResourceID)13, 0, g_levelWeaponSetID, 0);
    int count = WEAPON_SET(resource)->weapons->count;
    for (int i = 0; i < count; i++) {
        CPlayerWeaponObject *object = AddPlayerWeapon(WEAPON_SET(resource)->weapons->values[i]);
        if (object) ((CAnimObject *)object)->SetScript(script);
    }
    if (!thrownWeapon) {
        int crc = WEAPON_SET(resource)->grenade->values[0];
        if (crc) {
            int ammo = WEAPON_SET(resource)->grenadeAmmo->values[0];
            thrownWeapon = g_WeaponFactory.CreateWeapon(crc, (ISceneNode *)this, ammo);
            DebugMsg("Initializing player grenade CRC 0x%08x, start ammo %d \n", crc, ammo);
        } else {
            DebugMsg("Not initializing player grenade. \n");
        }
    }
    int slot = 0;
    for (WeaponMap::iterator it = weaponMap.begin(); it != weaponMap.end(); ++it) {
        body->AddWeapon(slot, (*it).second->weapon->crc, 999);
        slot++;
    }
    for (int j = 0; j < count; j++) {
        int enable = 1;
        if (WEAPON_SET(resource)->selectable->values[j] == 1) {
            int crc = WEAPON_SET(resource)->weapons->values[j];
            CPlayerWeaponObject *object = (*weaponMap.find(crc)).second;
            if (respawn) object->weapon->Empty();
            object->AddAmo(WEAPON_SET(resource)->ammo->values[j]);
            object->enabled = enable;
            object->DoneReloading();
        }
    }
    if (count) {
        ((ISceneNode *)this)->TriggerScriptEvent(164, 0, false);
        CycleWeapon(1, 0);
    }
}

#undef WEAPON_SET

void CPlayerObject::ReInit() {
    weaponMap.clear();
    Init();
}

void CPlayerObject::InitAI() {
    CAIPlayerDoodad *doodad = &aiDoodad;
    doodad->Init(this);
    aiObject = doodad->CAIPlayerDoodad::GetAIObject();
    ((CAIPlayerObject *)aiObject)->playerNode = (ISceneNode *)this;
}

CAIObject *CPlayerObject::GetAIObject() { return aiObject; }

void CPlayerObject::CleanUp() { aiDoodad.CleanUp(); }

void CPlayerObject::InitClass(CScreen *screen, CCamera *camera) {
    g_pScreen = screen;
    g_pCamera = camera;
}

CPlayerObject::~CPlayerObject() {
    if (flashSprite) {
        delete flashSprite;
        flashSprite = 0;
    }
    if (g_pMGCrossHair) {
        g_pMGCrossHair->~CSprite();
        g_pMGCrossHair = 0;
    }
}

void CPlayerObject::Draw(CDrawContext &context) {
    if (g_bInMultiplayerMode && context.viewport->view == viewWord)
        viewProjection = *(CMatrix *)EAGL::ViewPort::gpViewProjectionMatrix;

    CWeapon *weapon = GetCurrentWeapon();
    CPlayerWeaponObject *held = GetCurrentPlayerWeapon();
    pathBits.noShells = 0;
    if (pathBits.bit27) {
        if (weapon && held) {
            if (!weapon->reloading || !weapon->reserveAmmo) {
                int state = 3;
                if (!g_cheats.unknown_8)
                    state = held->zoomType;
                pathBits.noShells = state == 3;
            }
        } else if (pathBits.meleeImmune && weapon && (mountedGun->flags & 0x80000)) {
            pathBits.noShells = 1;
        }
    }

    if (!pathBits.meleeImmune || !mountedWeapon || !mountedWeapon->GetMuzzleFlashStatus()
        || !g_pStaticObjectMuzzleFlashNPC)
        return;

    float angle = mountedWeapon->field_35c;
    CMatrix flash;
    // The first flash works through the reference the inline initialization returns.
    CMatrix &firstFlash = flash;
    CMatrix world;
    if (!flags.bit18 || (mountedShotSide & 1)) {
        firstFlash.BuildScale(mmgMuzzleScale);
        RotateRoll(firstFlash, angle);
        PostMultiply(firstFlash, mountedOffset);
        ((ISceneNode *)mountedGun)->GetTMLocalToWorld(world);
        PostMultiply(firstFlash, world);
        ((IMovingSceneNode *)g_pStaticObjectMuzzleFlashNPC)->SetTMLocalToWorld(firstFlash);
        ((ISceneNode *)g_pStaticObjectMuzzleFlashNPC)->Draw(context);
    }
    if (flags.bit18 && (mountedShotSide & 2)) {
        flash.BuildScale(mmgMuzzleScale);
        RotateRoll(flash, angle + 3.14159274f);
        PostMultiply(flash, mountedOffsetAlt);
        ((ISceneNode *)mountedGun)->GetTMLocalToWorld(world);
        PostMultiply(flash, world);
        ((IMovingSceneNode *)g_pStaticObjectMuzzleFlashNPC)->SetTMLocalToWorld(flash);
        ((ISceneNode *)g_pStaticObjectMuzzleFlashNPC)->Draw(context);
    }
    if (mountedWeapon) {
        for (int i = 0; i < field_fc4; ++i) {
            int id = (&mmgMuzzleParticle)[i];
            if (id)
                mountedWeapon->CreateMuzzlePuff(id, flash);
        }
        mountedWeapon->muzzlePuff = 0;
    }
}

IVolume *CPlayerObject::GetLocalBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return localBox;
    case 0:
    case 1:
    case 2:
        return (IVolume *)&localCapsule;
    case 4:
        return 0;
    default:
        return 0;
    }
}

IVolume *CPlayerObject::GetWorldBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return worldBox;
    case 0:
    case 1:
    case 2:
        return (IVolume *)&worldCapsule;
    case 4:
        return 0;
    default:
        return 0;
    }
}

// The product of two matrices, written out.
#define E(i, j) (a.row[i].x * b.row[0].j + a.row[i].y * b.row[1].j + a.row[i].z * b.row[2].j + a.row[i].w * b.row[3].j)

static inline void Concat(CMatrix &r, const CMatrix &a, const CMatrix &b) {
    r.row[0].x = E(0, x); r.row[0].y = E(0, y); r.row[0].z = E(0, z); r.row[0].w = E(0, w);
    r.row[1].x = E(1, x); r.row[1].y = E(1, y); r.row[1].z = E(1, z); r.row[1].w = E(1, w);
    r.row[2].x = E(2, x); r.row[2].y = E(2, y); r.row[2].z = E(2, z); r.row[2].w = E(2, w);
    r.row[3].x = E(3, x); r.row[3].y = E(3, y); r.row[3].z = E(3, z); r.row[3].w = E(3, w);
}

#undef E

static inline void SetVector(CVector3 &to, const CVector3 &from) { to = from; }

void CPlayerObject::SetPlayersMountedMGPositions(CMatrix *matrix) {
    localToWorld = *matrix;
    PreMultiply(localToWorld, mountedPlayerOffset);
    CMatrix world;
    CMatrix *w = &world;
    const CMatrix *offset = &mountedOffset;
    Concat(*w, cameraMatrix, localToWorld);
    camera.CCamera::SetTMLocalToWorld(*w);
    camera.CCamera::AttemptUpdate(1.0f);
    CMatrix gun(*matrix);
    if (flags.bit18) {
        if (flags.bit17) offset = &mountedOffsetAlt;
    }
    PreMultiply(gun, *offset);
    SetVector(mountedWeapon->direction, gun.GetFront());
    SetVector(mountedWeapon->position, gun.GetPos());
}

// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-player.md.

static inline void SetLine(CVolCapsule &capsule, const CLine3 &line) { capsule.line = line; }

void CPlayerObject::StartPlayerCrouched() {
    pathBits.crouched = 1;
    pathBits.crouching = 0;
    field_270 = 0.0f;
    SetLine(localCapsule, CLine3(CVector3(0.0f, 0.0f, 0.0f), CVector3(0.0f, 0.0f, field_270)));
    worldCapsule.CVolCapsule::TransformedCopy(localCapsule, localToWorld);
}

// Every helper below is inferred, including its name and its boundary.
// The matrix helpers take a constant pointer because the original recomputes
// the frame address at each use, as it does for an inlined member's this.
static inline CVolCapsule &Capsule(CPlayerObject &player) { return player.localCapsule; }

static inline int IsLooking(const CPlayerObject::LookAtTarget &target) { return target.active; }

static inline void SetZ(CVector3 &v, float z) { v.z = z; }

static inline void SetPlanar(CVector3 *const out, const CVector3 &v) {
    out->x = v.x;
    out->y = v.y;
    out->z = 0.0f;
}

static inline void SetScaled(CVector3 &out, const CVector3 &v, float scale) {
    out.x = v.x * scale;
    out.y = v.y * scale;
    out.z = v.z * scale;
}

static inline float &Component(CVector3 &v, int i) { return (&v.x)[i]; }

static inline void SetBinoculars(CPlayerObject &player, bool on) { player.pathBits.binoculars = on; }

static inline void CopyMatrix(CMatrix *const matrix, const CMatrix &other) { *matrix = other; }

static inline void LoadIdentity(CMatrix *const matrix) { matrix->Ident(); }

static inline void MultiplyLeft(CMatrix *const matrix, const CMatrix &left) {
    CMatrix::s_TempMat = *matrix;
    matrix->Multiply(left, CMatrix::s_TempMat);
}

static inline void RotateInPlace(CMatrix *const matrix, const CVector3 &axis, float angle) {
    CMatrix rotation;
    CVector3 position = matrix->GetPos();
    matrix->SetPos(CVector3(0.0f, 0.0f, 0.0f));
    rotation.BuildRot(axis, angle);
    MultiplyLeft(matrix, rotation);
    matrix->SetPos(position);
}

static inline CVector3 EndCopy(const CLine3 &line) { return line.end; }

static inline int Input(const CPlayerObject &player, unsigned short key) {
    return g_inputMgr.GetValue((unsigned char)player.playerIndex, key);
}

static inline int ZoomType(const CPlayerWeaponObject *weapon) {
    return g_cheats.unknown_8 ? 3 : weapon->zoomType;
}

static inline const SPlayerProfile &Profile(const CPlayerObject &player) {
    SCoreGameSettings *settings = g_GameSettings.profile;
    return settings->profiles[settings->profileIndex[player.playerIndex]];
}

static inline void UnitDirection(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline void UnitDirectionXY(CVector3 &v) {
    float length = sqrtf(v.LengthSquaredXY());
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline void HideWeapon(CPlayerWeaponObject *weapon) {
    weapon->visible = 0;
    weapon->SetDrawDelay(1);
}

static inline float DirectionDot(const CVector3 &a, const CVector3 &b) {
    float result = a.x * b.x + a.y * b.y;
    result += a.z * b.z;
    return result;
}

static inline void RotateYaw(CMatrix *const matrix, float angle) {
    RotateInPlace(matrix, CVector3(0.0f, 0.0f, 1.0f), angle);
}

static inline void TransformVector(CVector3 &out, const CMatrix &m, const CVector3 &v) {
    CVector3 r;
    r.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x;
    r.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y;
    r.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z;
    out = r;
}

static inline float Min(float a, float b) {
    if (a > b)
        a = b;
    return a;
}

static inline float Max(float a, float b) {
    if (a < b)
        a = b;
    return a;
}

static inline float AirSpeed(float speed) { return 0.1f * speed; }

// Inferred local helper. While climbing the default is retained without a probe.
struct PlayerGroundContact {
    bool supported;

    PlayerGroundContact() : supported(false) {}

    void Test(const CPlayerObject &player, int result) {
        if (result == 1) {
            supported = false;
            if (!player.pathBits.peekAllowed)
                return;
        }
        supported = true;
    }
};

static inline void FrontOf(const TriggerObject *trigger, CVector3 &front) {
    CMatrix matrix;
    trigger->GetMatrix(matrix);
    front = matrix.GetFront();
}

void CPlayerObject::BeginUpdate(float dt) {
    CVector3 previous = velocity;
    SetZ(previous, 0.0f);

    float priorSpeed = sqrtf(previous.LengthSquaredXY());
    float turnMultiplier = TurnRateToTurnRateMultiplier(Profile(*this).unknown_24);
    for (WeaponMap::iterator it = weaponMap.begin(); it != weaponMap.end(); ++it)
        it->second->lightVolumes.Update(dt);

    PlayerGroundContact contact;
    float pitchRate = 0.0f;
    float yawRate = 0.0f;

    if (!pathBits.climbing) {
        const float margin = 0.05f;
        IVolume *world = (IVolume *)((ISceneNode *)g_scene.world)->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
        CVector3 start = localToWorld.GetPos();
        CLine3 line(start, CVector3(start.x, start.y, start.z - Capsule(*this).radius - margin));
        CVolFiber fiber(line);
        CCollision collision;
        CCDBObject::DisablePassThru(true);
        int result = world->TestCollision(fiber, collision, false);
        CCDBObject::DisablePassThru(false);
        contact.Test(*this, result);
    }
    bool onGround = contact.supported;

    if (Input(*this, 20)) {
        if (pathBits.meleeImmune)
            field_e20 = 0.0f;
        else if (flags.pitchWhileMounted)
            pitch = 0.0f;
    }
    bool jump = (bool)Input(*this, 10);
    if (g_cheats.unknown_c && jump)
        SlowMOH_Start(0.0f, 450.0f, 60.0f, 0.1f, 0);
    if ((float)fabs(fovRate) > 0.0f) {
        fov = (fovRate * dt) * 0.01668335125f + fov;
        if (fovRate > 0.0f) {
            if (fov >= fovTarget) {
                fovRate = 0.0f;
                fov = fovTarget;
            }
        } else if (fov <= fovTarget) {
            fovRate = 0.0f;
            fov = fovTarget;
        }
    }
    if (g_bInMultiplayerMode && fireDelay > 0)
        fireDelay -= (int)dt;
    CWeapon *weapon = GetCurrentWeapon();
    if (weapon && weapon->reloading && weapon->reserveAmmo)
        pathBits.noShells = 0;
    if (pathBits.noShells || pathBits.binoculars) {
        float zoom = Input(*this, 133) / 127.0f;
        float low = 5.0f;
        if (pathBits.meleeImmune && (mountedGun->flags & 0x80000))
            low = MathFunClamp(35.0f / mountedGun->zoomFov, low, 35.0f);
        if ((float)fabs(zoom) > 0.0f) {
            targetFov += 59.94f * (0.01f * zoom * dt);
            targetFov = MathFunClamp(targetFov, low, 35.0f);
        }
        TransitionFOV(targetFov, 140.0f);
    } else if (weapon && weapon->reloading) {
        TransitionFOV(35.0f, 140.0f);
    } else if (pathBits.bit27) {
        CPlayerWeaponObject *gun = GetCurrentPlayerWeapon();
        if (gun && ZoomType(gun) == 2)
            TransitionFOV(gun->zoomFov, 140.0f);
        else
            TransitionFOV(35.0f, 140.0f);
    } else if (!fovMode) {
        TransitionFOV(35.0f, 140.0f);
    }

    pathBits.bit26 = pathBits.bit27;
    float aim = Input(*this, 15);
    if (((GetCurrentPlayerWeapon() && ZoomType(GetCurrentPlayerWeapon()) && !flags.wielding) || pathBits.meleeImmune) &&
        (pathBits.peekAllowed || onGround || pathBits.mmgBlocked || pathBits.bit26)) {
        if (pathBits.bit27)
            pathBits.bit27 = aim > 16.0f;
        else
            pathBits.bit27 = aim > 32.0f;
    } else {
        pathBits.bit27 = 0;
    }
    if (!pathBits.bit27) {
        if (pathBits.peeking)
            localToWorld.SetPos(peekBase);
        pathBits.peeking = 0;
    }
    mountedShotSide = 0;
    if (pathBits.bit11 || !flags.pitchWhileMounted)
        pathBits.bit27 = 0;
    if (pathBits.binoculars)
        pathBits.bit27 = 1;
    if (pathBits.bit27) {
        if (!pathBits.bit26) {
            peekBase = localToWorld.GetPos();
            if (pathBits.mmgBlocked)
                aimAdjust.Enable();
            else
                aimAdjust.Disable();
        }
    } else {
        aimAdjust.Disable();
    }
    if (pathBits.crouched && !flags.canCrouch) {
        BeginStand();
    } else {
        bool crouch = (bool)Input(*this, 11);
        if (crouch && flags.pitchWhileMounted && (onGround || pathBits.mmgBlocked)) {
            if (pathBits.crouched)
                BeginStand();
            else
                BeginCrouch();
        }
    }

    int scheme = g_GameSettings.Get_PlayerControllerSetting(playerIndex);
    bool alternate = false;
    bool firstAxis = true;
    if (scheme <= 2) {
        alternate = scheme == 1;
    } else {
        short buttons[14];
        g_GameSettings.GetControllerButtons(playerIndex, scheme - 3, buttons, 14);
        if (buttons[0] == 18) {
            if (buttons[3] != 17)
                alternate = true;
        } else if (buttons[0] == 16) {
            firstAxis = false;
            alternate = false;
            if (buttons[3] != 15)
                alternate = true;
        }
    }
    if (!pathBits.crouching && flags.pitchWhileMounted) {
        if (pathBits.crouched) {
            float peek = 0.0f;
            if (pathBits.bit27) {
                if (g_bInMultiplayerMode) {
                    if (!alternate)
                        peek = -Input(*this, 6) / 127.0f;
                } else if (!alternate) {
                    peek = -Input(*this, 6) / 127.0f;
                }
            }
            if (peek < 0.01f)
                peek = 0.0f;
            PeekUp(peek);
        } else if (flags.canCrouch) {
            float duck = 0.0f;
            if (pathBits.bit27 && onGround && !alternate) {
                if (g_bInMultiplayerMode)
                    duck = Input(*this, 6) / 127.0f;
                else
                    duck = Input(*this, 6) / 127.0f;
            }
            if (duck < 0.01f)
                duck = 0.0f;
            DuckDown(duck);
        }
        if (field_28c > 0.04000000283f)
            field_28c = 0.04000000283f;
        else if (field_28c < -0.04000000283f)
            field_28c = -0.04000000283f;
        field_28c /= dt;
    }
    cameraOffset.z = EndCopy(Capsule(*this).line).z + CAMERA_CROUCH_OFFSET.z;
    if (pathBits.bit27) {
        if (flags.pitchWhileMounted) {
            float sign;
            if (g_bInMultiplayerMode || g_bCoopMultiplayer)
                sign = Profile(*this).unknown_28 ? -1.0f : 1.0f;
            else
                sign = g_inputMgr.padOption ? -1.0f : 1.0f;
            if (alternate) {
                if (firstAxis)
                    pitchRate = sign * Input(*this, 130) * (PHYS_TURNSPEED / 127.0f);
                else
                    pitchRate = sign * Input(*this, 132) * (PHYS_TURNSPEED / 127.0f);
            } else
                pitchRate = sign * Input(*this, 9) * (PHYS_TURNSPEED * PHYS_UPDOWN_PERCENT / 127.0f);
            yawRate = -Input(*this, 8) * (PHYS_TURNSPEED / 127.0f);
            CPlayerWeaponObject *gun = GetCurrentPlayerWeapon();
            if (gun || pathBits.meleeImmune) {
                float scale = 1.0f;
                if (pathBits.noShells) {
                    float low = 5.0f;
                    float minimum = 0.04f;
                    if (pathBits.meleeImmune && (mountedGun->flags & 0x80000)) {
                        low = MathFunClamp(35.0f / mountedGun->zoomFov, low, 35.0f);
                        minimum = MathFunClamp(0.3f / mountedGun->zoomFov, minimum, 0.3f);
                    } else if (g_bInMultiplayerMode) {
                        minimum = 0.06f;
                    }
                    float range = 35.0f - low;
                    scale = ((fov - 5.0f) / range) * (0.3f - minimum) + minimum;
                } else if (!pathBits.meleeImmune && ZoomType(gun) == 2) {
                    scale = gun->zoomTurnScale;
                }
                if (flags.superAimMode)
                    scale += scale;
                pitchRate *= scale;
                yawRate *= scale;
            }
        } else {
            yawRate = pitchRate = 0.0f;
        }
        if (!pathBits.bit17) {
            acceleration.x = 0.0f;
            acceleration.y = 0.0f;
            if (!pathBits.mmgBlocked)
                PeekLeftRight();
            else
                peekBase = localToWorld.GetPos();
        } else {
            peekBase = localToWorld.GetPos();
        }
        if (pathBits.peekAllowed || pathBits.peeking) {
            pathBits.bit17 = 0;
            acceleration.z = 0.0f;
        }
        jump = false;
    }
    if (pathBits.bit11) {
        CVector3 target, front;
        ((ISceneNode *)mountedGun)->GetPosition(target);
        CMatrix matrix;
        ((ISceneNode *)mountedGun)->GetTMLocalToWorld(matrix);
        MultiplyLeft(&matrix, mountedPlayerOffset);
        front = matrix.GetFront();
        CVector3 direction;
        direction = localToWorld.GetPos();
        direction.x = target.x - direction.x;
        direction.y = target.y - direction.y;
        direction.z = 0.0f;
        UnitDirectionXY(direction);
        if (DirectionDot(direction, front) < cosf(mmgYawLimit) &&
            mmgYawLimit < 3.141592741f && !pathBits.bit12) {
            BSObjectTriggerEvent(script, 170, 0, 0, true);
        } else {
            pathBits.meleeImmune = 1;
            pathBits.bit11 = 0;
            if (currentWeapon) {
                if (g_bInMultiplayerMode) {
                    CSoldierObject *soldier = (CSoldierObject *)body;
                    int slot = soldier->GetAttachPoint("rt_hand");
                    soldier->attachSlots[slot].active = 0;
                }
                HideWeapon(currentWeapon);
            }
            field_e20 = field_e1c = 0.0f;
            acceleration.Zero();
            pitch = 0.0f;
            localToWorld = matrix;
            Component(cameraOffset, 0) = 0.0f;
            Component(cameraOffset, 1) = 0.0f;
            Component(cameraOffset, 2) = 0.0f;
            if (g_bInMultiplayerMode) {
                CVector3 heading;
                heading = localToWorld.GetFront();
                UnitDirection(heading);
                field_e2c = MathFunAtan2F(heading.x, heading.y);
            }
        }
    } else if (pathBits.meleeImmune) {
        if (pathBits.bit12) {
            CHierObject *gun = ((ISceneNode *)mountedGun)->AsHierObject();
            CMatrix inherited;
            mmgHierarchy->DoBeginUpdate(dt, true);
            CopyMatrix(&inherited, gun->inheritedMatrix);
            CVector3 front = inherited.GetFront();
            if (!flags.mmgRotateWithMech) {
                float oldAngle = MathFunAtan2F(mmgDirection.x, mmgDirection.y);
                field_e1c -= MathFunAtan2F(front.x, front.y) - oldAngle;
            }
            mmgDirection = front;
            if (field_e1c > 3.141592741f)
                field_e1c -= 6.283185482f;
            else if (field_e1c < -3.141592741f)
                field_e1c += 6.283185482f;
        }

        float speed = mountedWeapon == turretWeapon ? PHYS_TURNSPEED : MMG_TURNSPEED;
        float sign;
        if (g_bInMultiplayerMode || g_bCoopMultiplayer)
            sign = Profile(*this).unknown_28 ? -1.0f : 1.0f;
        else
            sign = g_inputMgr.padOption ? -1.0f : 1.0f;
        if (alternate) {
            if (firstAxis)
                pitchRate = mmgTurnScale * (sign * Input(*this, 130) * (speed * PHYS_UPDOWN_PERCENT / 127.0f));
            else
                pitchRate = mmgTurnScale * (sign * Input(*this, 132) * (speed * PHYS_UPDOWN_PERCENT / 127.0f));
        } else {
            pitchRate = mmgTurnScale * (sign * Input(*this, 9) * (speed * PHYS_UPDOWN_PERCENT / 127.0f));
        }
        if (IsLooking(lookAt))
            pitchRate = 0.0f;
        float turn = -Input(*this, 8);
        if (IsLooking(lookAt))
            turn = 0.0f;
        yawRate = mmgTurnScale * turn * (speed / 127.0f);
        if ((float)fabs(turn) >= SPIN_THRESHOLD * turnMultiplier) {
            ACCUM_PUSH += SPIN_PUSH * dt;
            if (turn < 0.0f)
                yawRate -= ACCUM_PUSH;
            else
                yawRate += ACCUM_PUSH;
        } else {
            ACCUM_PUSH = 0.0f;
        }
        yawRate = MathFunClamp(yawRate, MIN_ANG_VEL_Z * turnMultiplier, MAX_ANG_VEL_Z * turnMultiplier);
        if (mountedWeapon == turretWeapon) {
            if (pitchRate == 0.0f && yawRate == 0.0f) {
                if (flags.flag24) {
                    BSObjectTriggerEvent(script, 23, 0, 0, true);
                    flags.flag24 = 0;
                }
            } else if (!flags.flag24) {
                BSObjectTriggerEvent(script, 22, 0, 0, true);
                flags.flag24 = 1;
            }
        }
        ShakeCamera(field_284, field_288, dt);
        field_e1c += yawRate * dt;
        field_e20 += pitchRate * dt;
        if (mmgYawLimit < 3.141592741f) {
            field_e1c = Min(mmgYawLimit, field_e1c);
            field_e1c = Max(-mmgYawLimit, field_e1c);
        }
        {
            float limited = mmgPitchLimit;
            if (limited > field_e20)
                limited = field_e20;
            field_e20 = limited;
        }
        {
            float limited = -mmgPitchLimit;
            if (limited < field_e20)
                limited = field_e20;
            field_e20 = limited;
        }

        if (field_e1c > 3.141592741f)
            field_e1c -= 6.283185482f;
        else if (field_e1c < -3.141592741f)
            field_e1c += 6.283185482f;

        CMatrix mount;
        if (!pathBits.bit12) {
            BSObject *object = (BSObject *)((ISceneNode *)mountedGun)->GetScriptObject();
            object->nativeObject->GetRotationMatrix(mount);
            CVector3 position;
            object->nativeObject->GetPosition(position);
            CMatrix view(localToWorld);
            view.SetPos(position);
            lookAt.UpdatePlayer(view, field_e1c, field_e20, dt);
            float yaw = field_e1c;
            RotateYaw(&mount, field_288 + yaw);

            CMatrix axis(mount);
            MultiplyLeft(&axis, mountedPlayerOffset);
            mount.Rotate(axis.GetRight(), -field_e20 - field_284);
            mount.SetPos(position);
            ((IMovingSceneNode *)mountedGun)->SetTMLocalToWorld(mount);
            SetPlayersMountedMGPositions(&mount);
        } else {
            CHierObject *gun = ((ISceneNode *)mountedGun)->AsHierObject();
            LoadIdentity(&mount);
            CVector3 position;
            ((ISceneNode *)gun)->GetPosition(position);
            CMatrix view;
            ((ISceneNode *)mountedGun)->GetTMLocalToWorld(view);
            lookAt.UpdatePlayer(view, field_e1c, field_e20, dt);
            float yaw = field_e1c;
            RotateYaw(&mount, field_288 + yaw);

            CMatrix axis(mount);
            MultiplyLeft(&axis, mountedPlayerOffset);
            CVector3 right = axis.GetRight();
            if (!flags.mmgFreeDown && field_e20 > 0.0f)
                field_e20 = 0.0f;
            mount.Rotate(right, -field_e20 - field_284);
            CQuaternion rotation;
            rotation.SetFromMatrix(mount);
            gun->SetRotation(rotation);
            gun->DoBeginUpdate(dt, false);
            ((ISceneNode *)mountedGun)->GetTMLocalToWorld(mount);
            SetPlayersMountedMGPositions(&mount);
            if (mmgBase) {
                CMatrix base;
                CHierObject *baseGun = ((ISceneNode *)mmgBase)->AsHierObject();
                LoadIdentity(&base);
                float yaw = field_e1c;
                RotateYaw(&base, field_288 + yaw);
                CQuaternion baseRotation;
                baseRotation.SetFromMatrix(base);
                baseGun->SetRotation(baseRotation);
                baseGun->DoBeginUpdate(dt, false);
            }
        }
        acceleration.Zero();
        cameraOffset.z = cameraOffset.y = cameraOffset.x = 0.0f;
    } else if (!pathBits.bit27) {
        field_e5c = field_e58 = 0.0f;
        if (onGround)
            pathBits.bit17 = 0;
        if (!pathBits.mmgBlocked) {
            float lateral = Input(*this, 7) / 127.0f;
            float forward = -Input(*this, 6) / 127.0f;
            if (pathBits.climbing) {
                if (!g_bInMultiplayerMode)
                    acceleration.x = lateral * PHYS_STRAFESPEED * 0.1f;
                else
                    acceleration.x = lateral * PHYS_STRAFESPEED * MP_SPEED_SCALE * 0.1f;
                acceleration.y *= 0.5f;
                Component(acceleration, 2) = pitch < 0.0f ? forward : -forward;
                Component(acceleration, 2) *= acceleration.z > 0.0f ? 0.04170837998f : 0.02502502687f;
            } else if (!pathBits.bit17) {
                if (onGround) {
                    if (!g_bInMultiplayerMode)
                        acceleration.x = lateral * PHYS_STRAFESPEED;
                    else
                        acceleration.x = lateral * PHYS_STRAFESPEED * MP_SPEED_SCALE;
                    Component(acceleration, 1) = forward;
                    if (g_bInMultiplayerMode)
                        Component(acceleration, 1) *= PHYS_RUNSPEED * MP_SPEED_SCALE;
                    else
                        Component(acceleration, 1) *= forward > 0.0f ? PHYS_RUNSPEED : 0.06673340499f;
                    field_10cc = 1.0f;
                } else {
                    if (!g_bInMultiplayerMode) {
                        float airSpeed = AirSpeed(PHYS_STRAFESPEED);
                        Component(acceleration, 0) += lateral * airSpeed;
                        Component(acceleration, 1) += forward * airSpeed;
                    } else {
                        float airSpeed = AirSpeed(PHYS_STRAFESPEED);
                        Component(acceleration, 0) += lateral * airSpeed * MP_SPEED_SCALE;
                        Component(acceleration, 1) += forward * airSpeed * MP_SPEED_SCALE;
                    }
                    float speed2 = acceleration.x * acceleration.x + acceleration.y * acceleration.y;
                    if (!g_bInMultiplayerMode) {
                        if (speed2 > PHYS_RUNSPEED * PHYS_RUNSPEED) {
                            float scale = PHYS_RUNSPEED / sqrtf(speed2);
                            acceleration.x *= scale;
                            acceleration.y *= scale;
                        }
                    } else if (speed2 > PHYS_RUNSPEED * PHYS_RUNSPEED * MP_SPEED_SCALE * MP_SPEED_SCALE) {
                        float scale = (PHYS_RUNSPEED * MP_SPEED_SCALE) / sqrtf(speed2);
                        acceleration.x *= scale;
                        acceleration.y *= scale;
                    }
                }
                if (pathBits.peekAllowed)
                    acceleration.z = 0.0f;
                if (pathBits.bit29 && !pathBits.peekAllowed) {
                    if (field_10cc > 0.01f)
                        field_10cc *= powf(0.99f, dt);
                    if (field_10cc < 0.01f)
                        field_10cc = 0.01f;
                    acceleration.x *= field_10cc;
                    acceleration.y *= field_10cc;
                }
            }
        } else {
            acceleration.Zero();
        }
        if (jump && pathBits.climbing)
            pathBits.climbing = 0;
        if (pathBits.crouched && onGround) {
            acceleration.x *= 0.25f;
            acceleration.y *= 0.25f;
        }
        if (flags.pitchWhileMounted) {
            float sign;
            if (g_bInMultiplayerMode || g_bCoopMultiplayer)
                sign = Profile(*this).unknown_28 ? -1.0f : 1.0f;
            else
                sign = g_inputMgr.padOption ? -1.0f : 1.0f;
            pitchRate = sign * Input(*this, 9) * (PHYS_TURNSPEED * PHYS_UPDOWN_PERCENT / 127.0f);
            float turn = -Input(*this, 8);
            yawRate = turn * (PHYS_TURNSPEED / 127.0f);
            if ((float)fabs(turn) >= SPIN_THRESHOLD * turnMultiplier) {
                ACCUM_PUSH += SPIN_PUSH * dt;
                if (turn < 0.0f)
                    yawRate -= ACCUM_PUSH;
                else
                    yawRate += ACCUM_PUSH;
            } else {
                ACCUM_PUSH = 0.0f;
            }
            yawRate = MathFunClamp(yawRate, MIN_ANG_VEL_Z * turnMultiplier, MAX_ANG_VEL_Z * turnMultiplier);
        } else {
            yawRate = pitchRate = 0.0f;
        }
    }

    if (!pathBits.mmgBlocked && !pathBits.peekAllowed && !pathBits.bit11 && !pathBits.meleeImmune &&
        !pathBits.climbing && !pathBits.climbCleared && acceleration.z <= 0.0f) {
        field_e10 = localToWorld.GetPos().z;
        pathBits.climbCleared = 1;
    }
    float fall = 0.0f;
    if (pathBits.climbCleared && (onGround || pathBits.bit29)) {
        pathBits.climbCleared = 0;
        fall = field_e10 - localToWorld.GetPos().z;
        if (fall > 4.0f) {
            if (IsInvincible()) {
                ((ISceneNode *)this)->TriggerScriptEvent(225, 0, false);
            } else if (flags.fallingDamage) {
                int damage = (int)((fall - 4.0f) * 5.0f);
                if (damage) {
                    hud.AddHitDirection(1);
                    hud.AddHitDirection(3);
                    hud.AddHitDirection(4);
                    hud.AddHitDirection(2);
                    g_inputMgr.SetFeedback((unsigned char)playerIndex, 11, 0, 3.0f, 0.15f);
                    ((ISceneNode *)this)->TriggerScriptEvent(225, (void *)damage, false);
                }
            }
        }
    }
    if (pathBits.bit18 && !pathBits.mmgBlocked) {
        pathBits.bit18 = 0;
        pathBits.bit17 = 1;
        CVector3 local;
        CMatrix inverse;
        inverse.FastInverse(localToWorld);
        TransformVector(local, inverse, force);
        acceleration += local;
        if (acceleration.z < 0.0f)
            acceleration.z = MathFunClamp(acceleration.z, -0.21f, 0.0f);
        else
            acceleration.z = MathFunClamp(acceleration.z, 0.0f, 0.21f);
    }
    if (onGround && jump && !pathBits.mmgBlocked && !pathBits.crouched && !pathBits.crouching) {
        BSObjectTriggerEvent(script, 360, 0, 0, false);
        acceleration.z += PHYS_JUMPSPEED;
        if (pathBits.bit17) {
            if (acceleration.z < 0.0f)
                acceleration.z = MathFunClamp(acceleration.z, -0.21f, 0.0f);
            else
                acceleration.z = MathFunClamp(acceleration.z, 0.0f, 0.21f);
        }
    } else {
        jump = false;
    }
    if (pathBits.crouching && !pathBits.mmgBlocked && field_28c > 0.0f)
        acceleration.x = acceleration.y = 0.0f;
    if (flags.bit20)
        ((IMovingSceneNode *)this)->Halt();
    TransformVector(velocity, localToWorld, acceleration);
    angularVelocityX = pitchRate;
    angularVelocityZ = yawRate;
    if (field_dc0 > 0.0f || flags.headingOverride) {
        velocity.x = 0.0f;
        velocity.y = 0.0f;
        acceleration.x = 0.0f;
        acceleration.y = 0.0f;
        if (field_dc0 > 0.0f)
            UpdateDeathSequence(dt);
    }
    if ((g_bCoopMultiplayer || g_bInMultiplayerMode) && spawnProtectTime > 0.0f)
        spawnProtectTime -= dt;

    bool secondary = (float)Input(*this, 22) > 0.0f;
    bool fire = (float)Input(*this, 13) > 0.0f;
    if (IsLooking(lookAt))
        fire = false;
    if (!flags.headingOverride) {
        if (!g_scene.GetPlayer(0)->hud.letterboxState) {
            if (!flags.hideWeapon) {
                if (currentWeapon || pathBits.meleeImmune) {
                    if (fire) {
                        if (fireDelay <= 0) {
                            BSObjectTriggerEvent(script, 16, 0, 0, true);
                            if (pathBits.meleeImmune && mountedWeapon != turretWeapon) {
                                static float osc = 0.0f;
                                static float osc_add = 1.0f;
                                static float max_osc = 1.0f;
                                static float osc_dist = 0.006f;
                                CMatrix matrix;
                                CVector3 offset;
                                if (!pathBits.bit12) {
                                    ((ISceneNode *)mountedGun)->GetTMLocalToWorld(matrix);
                                    SetScaled(offset, matrix.GetFront(), osc_dist * osc);
                                    offset += matrix.GetPos();
                                    matrix.SetPos(offset);
                                    ((IMovingSceneNode *)mountedGun)->SetTMLocalToWorld(matrix);
                                } else {
                                    osc_dist = 0.02f;
                                    SetScaled(offset, mountedPlayerOffset.GetFront(), osc * osc_dist);
                                    offset += mountedPlayerOffset.GetPos();
                                    mountedPlayerOffset.SetPos(offset);
                                }
                                osc += osc_add * dt;
                                if (osc >= max_osc || osc <= -max_osc) {
                                    osc = osc_add * max_osc;
                                    osc_add = -osc_add;
                                }
                            }
                        }
                    } else if (flags.flag12) {
                        BSObjectTriggerEvent(script, 149, 0, 0, true);
                        if (pathBits.meleeImmune)
                            mountedWeapon->Shoot((EWeaponShootType)1, 0.0f, -1.0f);
                        else
                            currentWeapon->Shoot((EWeaponShootType)1, 0);
                    } else if (pathBits.meleeImmune) {
                        mountedWeapon->Shoot((EWeaponShootType)1, 0.0f, -1.0f);
                    } else {
                        currentWeapon->Shoot((EWeaponShootType)1, 0);
                    }
                    flags.flag12 = fire;
                }
                if (!pathBits.noShells) {
                    if (Input(*this, 19))
                        BSObjectTriggerEvent(script, 19, 0, 0, false);
                    if (Input(*this, 14))
                        BSObjectTriggerEvent(script, 17, 0, 0, false);
                    if (Input(*this, 18))
                        BSObjectTriggerEvent(script, 18, 0, 0, false);
                    if (secondary)
                        BSObjectTriggerEvent(script, 20, 0, 0, false);
                    else if (flags.flag13)
                        BSObjectTriggerEvent(script, 150, 0, 0, false);
                    flags.flag13 = secondary;
                    if (Input(*this, 12) && flags.triggerChecks)
                        TriggerActivateMessages(script->gameObject.Get(), false);
                }
            } else if (pathBits.binoculars && Input(*this, 12)) {
                if (flags.triggerChecks)
                    TriggerActivateMessages(script->gameObject.Get(), false);
                lookAt.Disable();
                SetBinoculars(*this, false);
                SetHideWeapon(false);
                FreeBinocularOverlay();
            }
        }

        CVector3 planar;
        SetPlanar(&planar, velocity);

        float speed = sqrtf(planar.LengthSquaredXY());
        if (priorSpeed != speed) {
            if (speed > WALK_TO_RUN_TRANSITION) {
                if (field_112c != 2) {
                    BSObjectTriggerEvent(script, 132, (void *)2, 0, false);
                    field_112c = 2;
                }
            } else if (speed > STAND_TO_WALK_TRANSITION) {
                if (field_112c != 1) {
                    BSObjectTriggerEvent(script, 132, (void *)1, 0, false);
                    field_112c = 1;
                }
            } else if (field_112c) {
                BSObjectTriggerEvent(script, 132, 0, 0, false);
                field_112c = 0;
            }
        } else if (speed <= STAND_TO_WALK_TRANSITION && field_112c) {
            BSObjectTriggerEvent(script, 132, 0, 0, false);
            field_112c = 0;
        }
    }

    if (thrownWeapon) {
        thrownWeapon->Update(dt, false);
        CVector3 forward, origin;
        camera.CCamera::GetForward(forward);
        camera.CCamera::GetPosition(origin);
        thrownWeapon->position = origin;
        thrownWeapon->direction = forward;
    }
    if (lookatTrigger) {
        TriggerObject *trigger = lookatTrigger->nativeObject;
        CVector3 target;
        trigger->GetPosition(target);
        CVector3 front;
        FrontOf(trigger, front);
        UnitDirection(front);
        front *= lookatValue;
        target += front;

        CVector3 origin;
        ((ISceneNode *)this)->GetPosition(origin);
        CVector3 delta;
        delta.Set(target.x - origin.x, target.y - origin.y, target.z - origin.z);
        UnitDirection(delta);
        CVector3 forward;
        ((ISceneNode *)this)->GetForward(forward);
        UnitDirection(forward);
        if (acosf(DirectionDot(forward, delta)) < lookatAngle)
            BSObjectTriggerEvent(lookatTrigger, 265, 0, (BSObject *)((ISceneNode *)this)->GetScriptObject(), false);
    }

    position = localToWorld.GetPos();
    field_270 = EndCopy(Capsule(*this).line).z;

    aiObject->PreUpdate();
    PlaySounds(onGround, jump, fall, dt);
    if (!g_bInMultiplayerMode && !g_bCoopMultiplayer && !g_GameFlow.levelIsShell && Input(*this, 113))
        DisplayHint();
}

void CPlayerObject::UpdateAI(float elapsed) { aiObject->Update(elapsed); }

static float angVelX = 0.0f;
static float angVelZ = 0.0f;

void CPlayerObject::AttemptUpdateFacing(float dt) {
    angVelX = angularVelocityX;
    angVelZ = angularVelocityZ;
    if (!pathBits.meleeImmune) {
        lookAt.UpdatePlayer(localToWorld, yaw, pitch, dt);
        if (g_bInMultiplayerMode) {
            // Distinct from the controller at +0x1ca0 used for aim adjustment.
            targetFind.DetectTargets(localToWorld);
            targetFind.ChooseTarget();
            targetFind.ClearTargets();
        }
        ShakeCamera(field_284, field_288, dt);
        pitch += angularVelocityX * dt;
        yaw += angularVelocityZ * dt;
        if (yaw > 3.141592741f)
            yaw -= 6.283185482f;
        else if (yaw < -3.141592741f)
            yaw += 6.283185482f;

        float recovery = 0.0f;
        if (field_1130 < 0.0f) {
            if (pitch > field_1134)
                field_1130 += pitch - field_1134;
            if (field_1130 < 0.0f && GetCurrentPlayerWeapon()) {
                recovery = 0.003f * GetCurrentPlayerWeapon()->recoilRecovery * dt;
                if (-recovery < field_1130) {
                    recovery = -field_1130;
                    field_1130 = 0.0f;
                } else {
                    field_1130 += recovery;
                }
            } else {
                recovery = 0.0f;
                field_1130 = 0.0f;
            }
            pitch += recovery;
        }
        if (!cameraPitchUnhinged)
            pitch = MathFunClamp(pitch, -1.45f, 1.45f);
        float before = pitch;
        float kick = MathFunClamp(recoilPitch * dt, 0.0f, recoilPitch);
        pitch -= kick;
        if ((float)fabs(recoilYaw) > 0.0f) {
            yaw += MathFunRandomRealSigned(-recoilYaw * 0.5f, recoilYaw * 0.5f);
            recoilYaw = 0.0f;
        }
        field_1138 = -kick;
        if (!cameraPitchUnhinged)
            pitch = MathFunClamp(pitch, -1.45f, 1.45f);
        if ((float)fabs(recoilPitch) < 0.001f)
            recoilPitch = 0.0f;
        field_1130 += pitch - before;
        field_1134 = pitch;
        recoilPitch -= kick;
        if (recoilPitch < 0.0f)
            recoilPitch = 0.0f;
    }
    UpdateMovePath(dt);
    BuildPlayerView(*this);
}

static inline void SetCapsuleEndpoints(CVector3 &start, CVector3 &end, float height) {
    start.y = start.z = 0.0f;
    end.z = height;
    end.y = end.x = start.x = 0.0f;
}

static inline void Lift(CVector3 &v, float z, float height) {
    v.z = z;
    if (v.z > height) v.z = height;
}

void CPlayerObject::UpdateHeight(float dt) {
    float height = field_28c * dt + field_270;
    if (height > 1.1f) {
        pathBits.crouching = 0;
        height = 1.1f;
    } else if (height < 0.5f) {
        pathBits.crouching = 0;
        height = 0.5f;
    }
    CVector3 start;
    CVector3 end;
    SetCapsuleEndpoints(start, end, height);
    if (pathBits.peeking) {
        Lift(start, localCapsule.radius * 0.5f, height);
    }
    localCapsule.line = CLine3(start, end);
}

// Descriptive helpers for the component writes.
static inline void Raise(CVector3 &position, float offset) { position.z += offset; }

static inline void Scale(CVector3 &out, const CVector3 &v, float scale) {
    out.x = v.x * scale;
    out.y = v.y * scale;
    out.z = v.z * scale;
}

void CPlayerObject::AttemptUpdate(float dt) {
    if (g_bInMultiplayerMode || g_bCoopMultiplayer) {
        // The target prepares a temporary but does not submit it here.
        if (flags.headingOverride) {
            CVector3 position = localToWorld.GetPos();
            Raise(position, g_MPAnimMeshZOffset);
        } else {
            CMatrix tm(localToWorld);
            tm.Translate(CVector3(0.0f, 0.0f, g_MPAnimMeshZOffset));
        }
    }
    flags.bit14 = 0;
    field_10c8 = dt;
    if (pathBits.meleeImmune) {
        AttemptUpdateFacing(dt);
    } else if (pathBits.mmgBlocked) {
        if (flags.pitchWhileMounted) {
            if (!pathBits.bit27)
                yaw += field_10b0;
            float yawAdjust = 0.0f;
            float pitchAdjust = 0.0f;
            localToWorld.BuildRotZ(yaw + field_288);
            localToWorld.SetPos(field_10a0);
            const CMatrix &eye = cameraMatrix;
            CMatrix tm(localToWorld);
            CMatrix view;
            MultiplyRows(view.row, eye, tm);
            g_camera.CCamera::SetTMLocalToWorld(view);
            g_camera.CCamera::AttemptUpdate(1.0f);
            aimAdjust.UpdatePlayer(yawAdjust, pitchAdjust, g_camera);
            yaw -= yawAdjust;
            pitch -= pitchAdjust;
            if (!pathBits.bit27 && cameraPitchUnhinged)
                pitch += field_10b4;
            AttemptUpdateFacing(dt);
            BuildPlayerView(*this);
            localToWorld.BuildRotZ(yaw + field_288);
            localToWorld.SetPos(field_10a0);
        }
    } else {
        if (pathBits.bit28 && !pathBits.peekAllowed && !pathBits.peeking) {
            velocity.z += dt * -0.002727675484f;
            if (velocity.z > 0.3f)
                velocity.z = 0.3f;
            else if (velocity.z < -0.3f)
                velocity.z = -0.3f;
        }
        CVector3 step;
        Scale(step, velocity, dt);
        AttemptUpdateFacing(dt);
        localToWorld.BuildRotZ(yaw + field_288);
        localToWorld.SetPos(position);
        localToWorld.Translate(step);
    }
    UpdateHeight(dt);
    ((ISceneNode *)this)->UpdateCollisionVolumes();
    CClsnConstraintsBase &contacts = constraints;
    contacts.first.clear();
    pathFlags &= 0x1fffffff;
    contacts.second.clear();
    contacts.actors.clear();
    field_d40 = 0.0f;
}

static inline float NormalizeV(CVector3 &v) {
    float length = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (length != 0.0f) {
        float inverse = 1.0f / length;
        v.x *= inverse;
        v.y *= inverse;
        v.z *= inverse;
    }
    return length;
}

static inline float NormalizeXY(CVector3 &v) {
    float length = sqrtf(v.x * v.x + v.y * v.y);
    if (length != 0.0f) {
        float inverse = 1.0f / length;
        v.x *= inverse;
        v.y *= inverse;
        v.z *= inverse;
    }
    return length;
}

static inline void SetCross(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    CVector3 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    out.Set(r.x, r.y, r.z);
}

#define ROW(i) { float x = a.row[i].x, y = a.row[i].y, z = a.row[i].z, w = a.row[i].w; \
    r.row[i].x = x * b.row[0].x + y * b.row[1].x + z * b.row[2].x + w * b.row[3].x; \
    r.row[i].y = x * b.row[0].y + y * b.row[1].y + z * b.row[2].y + w * b.row[3].y; \
    r.row[i].z = x * b.row[0].z + y * b.row[1].z + z * b.row[2].z + w * b.row[3].z; \
    r.row[i].w = x * b.row[0].w + y * b.row[1].w + z * b.row[2].w + w * b.row[3].w; }
static inline void ConcatRows(CMatrix &r, const CMatrix &a, const CMatrix &b) {
    ROW(0) ROW(1) ROW(2) ROW(3)
}
static inline void AddZ(CVector3 &v, float d) { v.z += d; }
static inline void SubXY(CVector3 &v, const CVector3 &o) { v.x -= o.x; v.y -= o.y; }
static inline void ClearZ(CVector3 &v) { v.z = 0.0f; }
static inline float DotV(const CVector3 &a, const CVector3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
void CPlayerObject::CommitUpdate() {
    if (g_bInMultiplayerMode || g_bCoopMultiplayer) {
        if (flags.headingOverride) {
            CVector3 position = localToWorld.GetPos();
            AddZ(position, g_MPAnimMeshZOffset);
            ((IMovingSceneNode *)body)->SetPosition(position);
        } else if (!pathBits.meleeImmune) {
            CMatrix tm(1);
            tm.Translate(localToWorld.GetPos());
            tm.Translate(CVector3(0.0f, 0.0f, g_MPAnimMeshZOffset));
            ((IMovingSceneNode *)body)->SetTMLocalToWorld(tm);
        }
        CVector3 direction = localToWorld.GetPos();
        direction -= position;
        SetZ(direction, 0.0f);
        float speed = NormalizeXY(direction);
        int type = 0;
        if (speed > STAND_TO_WALK_TRANSITION) {
            CVector3 front = localToWorld.GetFront();
            NormalizeV(front);
            float dot = DotV(front, direction);
            if (dot < -0.7071f) {
                type = 4;
            } else if (dot < 0.7071f) {
                ClearZ(front);
                SetZ(direction, 0.0f);
                SetCross(front, front, direction);
                if (front.z > 0.0f) type = 3;
                else type = 2;
            } else {
                type = 1;
            }
        }
        if (pathBits.mmgBlocked) ((CAnimatedPlayer *)body)->SetFlocoParams(0.0f, 0);
        else ((CAnimatedPlayer *)body)->SetFlocoParams(speed, type);
    }

    int blocked = pathBits.mmgBlocked;

    if (!blocked) {
        IVolume *world = (IVolume *)((ISceneNode *)g_scene.world)->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
        CVector3 start = localToWorld.GetPos();
        if (pathBits.peeking) start = peekBase;
        AddZ(start, 0.39f);
        CLine3 line(start, CVector3(start.x, start.y, -10000.0f));
        CVolFiber fiber(line);
        CCollision collision;
        CCDBObject::DisablePassThru(true);
        int result = world->TestCollision(fiber, collision, false);
        CCDBObject::DisablePassThru(false);
        static int toggle = 1;
        if (result == 1) {
            if (toggle) toggle = blocked;
            acceleration.Zero();
            velocity.Zero();
            pathBits.peekAllowed = 1;
            ((ISceneNode *)this)->AttemptUpdate(0.0f);
            return;
        }
        toggle = 1;
    } else {
        CMatrix tm(localToWorld);
        const CMatrix &eye = cameraMatrix;
        CMatrix view;
        ConcatRows(view, eye, tm);
        camera.CCamera::SetTMLocalToWorld(view);
        float fovRadians = fov * 0.0174532942f;
        camera.CCamera::SetPerspective(fovRadians, fovRadians * CCamera::ASPECT_4x3);
        camera.CCamera::AttemptUpdate(1.0f);
        // The controller at +0x1ca0 is viewed as TargetFind elsewhere; the symbol names AimAdjust.
        aimAdjust.UpdateTarget(camera);
        CPlayerWeaponObject *weapon = GetCurrentPlayerWeapon();
        if (!flags.hideWeapon && weapon) {
            weapon->UpdateWeaponTransforms();
            weapon->UpdateMuzzleFlash();
            if (thrownWeapon) {
                CVector3 forward, eye;
                camera.CCamera::GetForward(forward);
                camera.CCamera::GetPosition(eye);
                thrownWeapon->position = eye;
                thrownWeapon->direction = forward;
            }
        }
    }

    if (flags.bit20) {
        velocity.Zero();
        acceleration.Zero();
    }

    position = localToWorld.GetPos();

    const CVector3 &end = EndCopy(localCapsule.line);

    field_270 = end.z;

}

#undef ROW

void CPlayerObject::PostUpdate(float dt) {
    if (mountedWeapon) {
        if (pathFlags & 0x1000) {
            CMatrix gun;
            CMatrix *m = &gun;
            ((ISceneNode *)mountedGun)->GetTMLocalToWorld(*m);
            const CMatrix *offset = &mountedOffset;
            if (flags.bit18) {
                if (flags.bit17) offset = &mountedOffsetAlt;
            }
            PreMultiply(*m, *offset);
            SetVector(mountedWeapon->direction, gun.GetFront());
            SetVector(mountedWeapon->position, gun.GetPos());
        }
        unsigned int path = pathFlags;
        CWeapon *weapon = mountedWeapon;
        bool active = false;
        if (!(path & 0x8000)) {
            if (path & 0x08000000) active = false;
            else active = true;
        }
        weapon->Update(dt, active);
        if (mountedWeapon->field_30) {
            if (flags.bit18) {
                char value = mountedShotSide;
                bool second = flags.bit17;
                char side = value | 1;
                if (second) side = value | 2;
                flags.bit17 = !second;
                mountedShotSide = side;
            }
            if (flags.bit19) EjectMountedMGShell();
        }
    }
}

static void PlaySoundAlias(ISceneNode *node, unsigned int alias) {
    SoundAliasEvent instance;
    SoundAliasEvent &event = instance;
    SceneNodeSoundEmitter emitter;
    CVector3 position;
    if (node) {
        node->GetPosition(position);
        emitter.SetSceneNode(node);
        event.emitter = &emitter;
    }
    event.alias = alias;
    event.SoundAliasEvent::SendEvent();
}

static inline void Prompt(CPlayerObject *player, int message) {
    if (message > 0) {
        appendMessageToPrompt(g_pPopUpMessageHandler->tables[0].GetString(message), player->viewWord);
        displayPromptBuffer(player->promptSlot, -1.0f);
    }
}

static inline void NotifyPickup(PickupInfo &pickup) {
    if (pickup.script)
        BSObjectTriggerEvent(pickup.script, 116, 0, 0, true);
}

void CPlayerObject::HitPickup(CStaticObject *object) {
    PickupInfo pickup;
    DumpObject *dump = HitDumpObject(object, &pickup);
    if (!dump)
        return;

    CPlayerWeaponObject *slot = GetWeaponByCRC(pickup.value04);
    if (slot) {
        bool acquired = false;
        CWeapon *weapon = slot->weapon;
        if (!slot->IsSelectable() && pickup.value20 == 3) {
            acquired = true;
            slot->enabled = acquired;
            if (!currentWeapon)
                CycleWeapon(1, 0);
        }
        int maximum = weapon->properties->infoValue1;
        int reserve = weapon->reserveAmmo;
        bool added = false;
        if (pickup.value00 > 0 && reserve < maximum) {
            slot->AddAmo(pickup.value00);
            if (acquired) {
                slot->DoneReloading();
                Prompt(this, pickup.value08);
            } else {
                Prompt(this, pickup.value0c);
            }
            added = true;
        }
        if (added) {
            NotifyPickup(pickup);
            ((ISceneNode *)this)->TriggerScriptEvent(164, 0, false);
            PlaySoundAlias((ISceneNode *)this, pickup.value18);
            MarkDumpObjectForDestruction(dump);
        }
    } else if (thrownWeapon && thrownWeapon->crc == pickup.value04) {
        CWeapon *weapon = thrownWeapon;
        int count = GetNumGrenades();
        int maximum = weapon->properties->infoValue1;
        bool added = false;
        if (pickup.value00 > 0 && count < maximum) {
            Prompt(this, pickup.value0c);
            weapon->AddAmo((short)pickup.value00);
            NotifyPickup(pickup);
            added = true;
        }
        if (added) {
            PlaySoundAlias((ISceneNode *)this, pickup.value18);
            MarkDumpObjectForDestruction(dump);
        }
    } else if (pickup.value10) {
        PlaySoundAlias((ISceneNode *)this, pickup.value18);
        Prompt(this, pickup.value08);
        BSSendMessage(379, pickup.script, 0, 0, this);
        NotifyPickup(pickup);
        MarkDumpObjectForDestruction(dump);
    } else {
        BSObject *owner = (BSObject *)((ISceneNode *)this)->GetScriptObject();
        if (!owner)
            return;
        float *health = (float *)owner->gameObject->GetScriptData();
        if (!owner->nativeObject || !health)
            return;
        float maximum = (float)owner->nativeObject->GetInt("HitPoints");
        bool healed = false;
        float next = *health + (float)pickup.value00;
        if (*health != maximum) {
            if (next > maximum) next = maximum;
            if (next < 0.0f) next = 0.0f;
            *health = next;
            healed = true;
            PlaySoundAlias((ISceneNode *)this, pickup.value18);
            Prompt(this, pickup.value08);
        }
        if (healed) {
            NotifyPickup(pickup);
            MarkDumpObjectForDestruction(dump);
        }
    }
}

void CPlayerObject::OnCollision(const CCollision &collision) {
    bool first = collision.first == this;
    ISceneNode *other = (ISceneNode *)(collision.first != this ? collision.first : collision.second);
    if (g_bInMultiplayerMode && other->AsBotObject() && !other->AsBotObject()->fireBlockState)
        return;
    if (other->GetCollisionId() == 14) {
        HitPickup((CStaticObject *)other);
        return;
    }
    if (other->AsBullet())
        return;
    float speedSquared = acceleration.LengthSquared();
    if (!other->AsSoldierObject() || speedSquared > 0.002f * 0.002f)
        constraints.AddConstraints(collision, first);
    float sign = first ? -1.0f : 1.0f;
    if (!other->AsSoldierObject() && !other->AsPlayerObject()) {
        for (SClsnContact *hit = collision.contacts; hit; hit = hit->next) {
            const CDBTri *surface = (const CDBTri *)hit->feature;
            if (hit->separation >= 0.0f)
                continue;
            if (sign * hit->normal.z > 0.642f) {
                pathBits.peekAllowed = 1;
            } else if (surface) {
                if (CSurfaceType::IsClimbable(surface->surface, surface->flags >= 0) &&
                    hit->normal.z > 0.01f)
                    pathBits.peekAllowed = 1;
                else if (sign * hit->normal.z > 0.01f)
                    pathBits.bit29 = 1;
            } else if (sign * hit->normal.z > 0.01f) {
                pathBits.bit29 = 1;
            }

            if (other->AsWorldObject() && hit->normal.z > field_d40) {
                field_d40 = hit->normal.z;
                surfaceSound = surface ? CSurfaceType::GetSoundIndex(surface->surface, surface->flags >= 0) : 40;
                if (g_bInMultiplayerMode)
                    ((CAnimObject *)body)->groundSound = surfaceSound;
            }

            if (field_28c > 0.0f && hit->normal.z < 0.0f) {
                if (pathBits.crouching && flags.canCrouch) {
                    if (hit->normal.z < -0.28f || hit->separation < -0.02f) {
                        field_28c = -field_28c;
                        UpdateHeight(field_10c8);
                        BeginCrouch();
                    }
                } else if (hit->normal.z < -0.28f || hit->separation < -0.02f) {
                    field_28c = -field_28c;
                    UpdateHeight(field_10c8);
                    field_28c = 0.0f;
                }
            }
        }
    }
    pathBits.unknown_31 = 1;
}

static inline float Dot(const CVector3 &a, const CVector3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

void CPlayerObject::HandleBulletCollision(CBullet *bullet, const CCollision &collision) {
    if (flags.headingOverride) return;
    bool grenade = false;
    CProjectileBullet *projectile = bullet->AsProjectile();
    CThrownBullet *thrown = bullet->AsThrown();
    if (thrown && (thrown->type == 4 || thrown->type == 7)) grenade = true;
    if (projectile || grenade) {
        BS_STRUCT_HitByBulletInfo_struct *info = (BS_STRUCT_HitByBulletInfo_struct *)BSEventGetEventMemoryBlock(32);
        info->bulletType = bullet->GetScriptBulletType();
        info->damage = bullet->GetDamage();
        ISceneNode *firer = bullet->GetFiredBy();
        if (firer) info->source = (BSObject *)firer->GetScriptObject();
        else info->source = (BSObject *)firer;
        CVector3 direction, forward, right;
        const CVector3 &d = direction;
        bullet->GetForward(direction);
        ((ISceneNode *)this)->GetForward(forward);
        ((ISceneNode *)this)->GetRightward(right);
        float front = Dot(forward, d);
        float side = Dot(right, d);
        if (side < -0.7071f) {
            hud.AddHitDirection(2);
            info->direction = 3;
        } else if (side > 0.7071f) {
            hud.AddHitDirection(4);
            info->direction = 2;
        } else if (front < 0.0f) {
            hud.AddHitDirection(1);
            info->direction = 0;
        } else {
            hud.AddHitDirection(3);
            info->direction = 1;
        }
        if (IsInvincible()) info->damage = 0.0f;
        else if (g_cheats.oneHitKills) info->damage = 1000.0f;
        if (g_bInMultiplayerMode) {
            int team = firer->AsMovingNode()->GetTeam();
            if (g_bTeamDM && g_GameSettings.profile->field_32074 >= 0 && team == ((IMovingSceneNode *)this)->GetTeam())
                info->damage = 0.0f;
            if (spawnProtectTime > 0.0f) info->damage = 0.0f;
            int location = collision.contacts->feature;
            info->location = location;
            if (location >= 0) {
                if (location <= 1) info->damage *= 3.0f;
            }
            SetMPShotLocation(info);
        }
        BSObjectTriggerEvent(script, 40, info, 0, false);
        float strength = MathFunClamp(info->damage * 0.05f, 0.0f, 1.0f);
        if (g_bInMultiplayerMode) g_inputMgr.SetFeedback((unsigned char)playerIndex, 12, 0, strength, 0.1f);
        else g_inputMgr.SetFeedback((unsigned char)playerIndex, 12, 0, strength, 0.1f);
        CVector3 position;
        ((ISceneNode *)bullet)->GetPosition(position);
        unsigned short kind = 1;
        if (thrown) {
            kind = 2;
            if (thrown->type == 4) kind = 6;
        }
        PlayImpactSound(41, kind, position, true);
        if (thrown && thrown->type == 4) thrown->MarkForDestruction(0);
    }
    if (g_bInMultiplayerMode && thrown) thrown->Explode();
}

void CPlayerObject::UpdateCollisionVolumes() {
    worldCapsule.CVolCapsule::TransformedCopy(localCapsule, localToWorld);
    CVector3 minimum, maximum;
    worldCapsule.CVolCapsule::GetExtents(minimum, maximum);
    extentMinX->value = minimum.x;
    extentMinY->value = minimum.y;
    extentMaxX->value = maximum.x;
    extentMaxY->value = maximum.y;
}

static inline void SetSub(CVector3 &r, const CVector3 &a, const CVector3 &b) {
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
}

static inline void TransformDirection(CVector3 &out, const CMatrix &m, const CVector3 &v) {
    CVector3 r;
    r.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x;
    r.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y;
    r.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z;
    out = r;
}

int CPlayerObject::Constrain(float scale) {
    unsigned int f = *(unsigned int *)&flags;
    f &= ~0x100000;
    *(unsigned int *)&flags = f;
    if (flags.bit14) return 1;
    if (pathBits.meleeImmune) return 1;
    if (pathFlags & 0x200) return 1;
    CVector3 start = localToWorld.GetPos();
    float one = 1.0f;
    float weight = pathBits.peeking ? 0.0f : 1.0f;
    float other = pathBits.peeking ? 0.0f : 1.0f;
    int satisfied = constraints.SatisfyConstraints(localToWorld, one, weight, other);
    flags.bit20 = satisfied ^ 1;
    CVector3 moved;
    CVector3 end = localToWorld.GetPos();
    SetSub(moved, end, start);
    moved *= 1.0f / field_10c8;
    float speed = sqrtf(moved.x * moved.x + moved.y * moved.y + moved.z * moved.z);
    if (speed > 0.3f) {
        float s = 0.3f / speed;
        moved *= s;
        moved *= field_10c8;
        start += moved;
        localToWorld.SetPos(start);
    }
    if (velocity.z > 0.0f && moved.z < 0.0f) velocity.z = 0.0f;
    if (flags.bit20) {
        velocity.Zero();
        acceleration.Zero();
    } else {
        CMatrix inverseTM;
        inverseTM.FastInverse(localToWorld);
        TransformDirection(acceleration, inverseTM, velocity);
    }
    return satisfied;
}

void CPlayerObject::GetTMLocalToWorld(CMatrix &m) const { m = localToWorld; }

int CPlayerObject::IsVisible(CDrawContext &context) const {
    if (localBox) worldBox->TransformedCopy(*localBox, localToWorld);
    context.clipFlags = 63;
    return 1;
}

unsigned int CPlayerObject::IsDrawEnabled() const { return 1; }

EClsnId CPlayerObject::GetCollisionId() const { return collisionId; }

void CPlayerObject::Reset() {
    localToWorld.Ident();
    cameraMatrix.Ident();
    acceleration.Zero();
    velocity.Zero();
    position.Zero();
    field_10cc = 1.0f;
    pathFlags &= 0x9fffffff;
    field_270 = 1.1f;
    yaw = 0.0f;
    pitch = 0.0f;
    field_288 = 0.0f;
    field_284 = 0.0f;
    field_dc0 = 0.0f;
    field_d40 = 0.0f;
    field_28c = 0.0f;
    field_10a0.Zero();
    currentWeapon = 0;
    field_d48 = 0;
    weaponMap.clear();
    CPlayerWeaponObject::m_pPlayerWeaponFirst = 0;
    if ((g_bInMultiplayerMode || g_bCoopMultiplayer) && body) ((CSoldierObject *)body)->RemoveWeapons();
    field_e8c = 0;
    field_e90 = 0;
    turretWeapon = 0;
    lookAt.Disable();
    aimAdjust.Disable();
    cameraShake.SetShake(0.0f, 0.0f);
    backgroundShake.SetShake(0.0f, 0.0f);
}

void CPlayerObject::Halt() {
    acceleration.Zero();
    velocity.Zero();
    field_28c = 0.0f;
}

void CPlayerObject::PreTransform(const CMatrix &m) {
    CMatrix::s_TempMat = localToWorld;
    localToWorld.Multiply(m, CMatrix::s_TempMat);
}

void CPlayerObject::Transform(const CMatrix &m) {
    CMatrix::s_TempMat = localToWorld;
    localToWorld.Multiply(CMatrix::s_TempMat, m);
}

void CPlayerObject::SetTMLocalToWorld(const CMatrix &matrix) {
    localToWorld = matrix;
    float roll;
    matrix.ToEulerXYZ(pitch, roll, yaw);
    cameraMatrix.BuildTrans(cameraOffset);
    if (!(pathFlags & 0x200) || flags.pitchWhileMounted)
        RotatePitch(cameraMatrix, pitch);
    position = localToWorld.GetPos();
}

void CPlayerObject::SetPosition(const CVector3 &v) { localToWorld.SetPos(v); }

void CPlayerObject::SetBasis(const CVector3 &right, const CVector3 &front, const CVector3 &up) {
    localToWorld.SetRight(right);
    localToWorld.SetFront(front);
    localToWorld.SetUp(up);
}

void CPlayerObject::Move(const CVector3 &v) { localToWorld.Translate(v); }

void CPlayerObject::Rotate(const CVector3 &axis, float angle) { localToWorld.Rotate(axis, angle); }

void CPlayerObject::Pitch(float angle) { pitch += angle; }

void CPlayerObject::Roll(float) {}

void CPlayerObject::Yaw(float angle) {
    RotateYaw(localToWorld, angle);
    yaw += angle;
}

void CPlayerObject::Orthonormalize() { localToWorld.Orthonormalize(); }

void CPlayerObject::GetPosition(CVector3 &v) const { v = localToWorld.GetPos(); }

static inline CVector3 Start(const CLine3 &line) { return line.start; }

static inline CVector3 End(const CLine3 &line) { return line.end; }

void CPlayerObject::GetCentroid(CVector3 &v) const {
    const CLine3 *line = &worldCapsule.line;
    CVector3 max(End(*line));
    const CVector3 &to = max;
    CVector3 from(Start(*line));
    v.x = from.x + (to.x - from.x) * 0.5f;
    v.y = from.y + (to.y - from.y) * 0.5f;
    v.z = from.z + (to.z - from.z) * 0.5f;
}

void CPlayerObject::GetRightward(CVector3 &v) const { v = localToWorld.GetRight(); }

void CPlayerObject::GetForward(CVector3 &v) const { v = localToWorld.GetFront(); }

void CPlayerObject::GetUpward(CVector3 &v) const { v = localToWorld.GetUp(); }

void CPlayerObject::ApplyForceTo(const CVector3 &direction, float amount) {
    pathFlags |= 0x40000;
    float scale = amount * 0.001953125f;
    force = direction;
    float length = sqrtf(force.LengthSquared());
    if (length != 0.0f) force *= 1.0f / length;
    force *= scale;
}

// The player's script data block; only what CycleWeapon writes.
struct PlayerScriptData {
    unsigned char unknown_0[4];
    int weaponCrc;
    CPlayerWeaponObject *weapon;
};

int CPlayerObject::CycleWeapon(int direction, int crc) {
    CPlayerWeaponObject *weapon;
    if (!currentWeapon) {
        weapon = weaponList;
        do {
            if (weapon->IsSelectable() && (!crc || crc == weapon->weapon->crc)) break;
            weapon = weapon->next;
        } while (weapon != weaponList);
    } else {
        weapon = direction > 0 ? currentWeapon->next : currentWeapon->previous;
        while ((weapon != currentWeapon && !weapon->IsSelectable()) ||
               (crc && crc != weapon->weapon->crc)) {
            weapon = direction > 0 ? weapon->next : weapon->previous;
        }
    }
    if (currentWeapon) {
        if (!currentWeapon->IsSelectable() || weapon != currentWeapon) {
            currentWeapon->Shoot((EWeaponShootType)1, 0);
            CPlayerWeaponObject *held = currentWeapon;
            held->visible = 0;
            held->SetDrawDelay(1);
            currentWeapon->weapon->reloading = 0;
        }
    }
    if (weapon != currentWeapon) {
        currentWeapon = weapon;
        weapon->visible = 1;
        weapon->SetDrawDelay(1);
        PlayerScriptData *data = (PlayerScriptData *)script->gameObject->GetScriptData();
        data->weapon = currentWeapon;
        CWeapon *held = currentWeapon->weapon;
        data->weaponCrc = held->crc;
        if (g_bInMultiplayerMode || g_bCoopMultiplayer) {
            int slot = ((CAnimatedPlayer *)body)->GetWeaponSlot(held);
            ((CSoldierObject *)body)->SetCurrentWeapon(slot, 0, true);
        }
        return 1;
    }
    currentWeapon = 0;
    return 0;
}

CPlayerWeaponObject *CPlayerObject::GetCurrentPlayerWeapon() const {
    if (pathBits.meleeImmune) return 0;
    return currentWeapon;
}

CWeapon *CPlayerObject::GetCurrentWeapon() const {
    if (pathBits.meleeImmune) return mountedWeapon;
    else if (currentWeapon) return currentWeapon->weapon;
    else return 0;
}

CPlayerWeaponObject *CPlayerObject::GetWeaponByCRC(int crc) const {
    WeaponMap::const_iterator it = weaponMap.find(crc);
    if (it != weaponMap.end()) return it->second;
    return 0;
}

void CPlayerObject::FreeBinocularOverlay() {
    if (binocularOverlay) {
        delete binocularOverlay;
        binocularOverlay = 0;
    }
}

void *CPlayerObject::GetCurrentBulletSprite() const {
    if (pathBits.meleeImmune) return mountedWeapon->GetBulletSprite();
    if (currentWeapon) return currentWeapon->weapon->GetBulletSprite();
    return 0;
}

int CPlayerObject::GetCurrentWeaponClipAmoCount() const {
    if (pathBits.meleeImmune) return mountedWeapon->loadedAmmo;
    else if (currentWeapon) return currentWeapon->weapon->loadedAmmo;
    else return 0;
}

int CPlayerObject::GetCurrentWeaponReserveAmoCount() const {
    if (pathBits.meleeImmune) return mountedWeapon->reserveAmmo;
    else if (currentWeapon) return currentWeapon->weapon->reserveAmmo;
    else return 0;
}

void CPlayerObject::SetCameraShake(float a, float b, float c, float d) { cameraShake.SetShake(a, b, c, d); }

void CPlayerObject::StartCameraShake(float a, float b) { cameraShake.SetShake(a, b); }

void CPlayerObject::StopCameraShake(float time) { cameraShake.SetShake(0.0f, time); }

void CPlayerObject::StartBackgroundCameraShake(float a, float b) { backgroundShake.SetShake(a, b); }

void CPlayerObject::StopBackgroundCameraShake(float time) { backgroundShake.SetShake(0.0f, time); }

void CPlayerObject::DoMotionShake(float amount, float rate) {
    motionShakeRate = rate;
    motionShakeAmount = amount;
    motionShakeTime = 0.0f;
    if (amount > 0.0f)
        flags.motionShake = 1;
    else
        flags.motionShake = 0;
}

static inline float SumOfSquares(const CVector3 &v) {
    float sum = v.x * v.x + v.y * v.y;
    sum += v.z * v.z;
    return sum;
}

void CPlayerObject::ShakeCamera(float &a, float &b, float dt) {
    if (cameraShake.IsActive() || backgroundShake.IsActive()) {
        cameraShake.Update(dt);
        backgroundShake.Update(dt);
        if (backgroundShake.current > cameraShake.current) backgroundShake.Evaluate(a, b);
        else cameraShake.Evaluate(a, b);
    }
    if (flags.motionShake) {
        float step = motionShakeAmount / motionShakeRate;
        float ratio;
        if (!g_bInMultiplayerMode) ratio = SumOfSquares(velocity) / (PHYS_RUNSPEED * PHYS_RUNSPEED);
        else ratio = SumOfSquares(velocity) / (PHYS_RUNSPEED * PHYS_RUNSPEED * MP_SPEED_SCALE * MP_SPEED_SCALE);
        if (ratio > 1.0f) ratio = 1.0f;
        ratio *= motionShakeAmount;
        if (ratio >= motionShakeTime) motionShakeTime += step;
        else motionShakeTime -= step;
        if (motionShakeTime > motionShakeAmount) motionShakeTime = motionShakeAmount;
        else if (motionShakeTime < 0.0f) motionShakeTime = 0.0f;
        float range = motionShakeTime * 0.25f;
        float low = -range;
        b += MathFunRandomReal(low, range);
        a += MathFunRandomReal(low, range);
    }
    if (!cameraShake.IsActive() && !backgroundShake.IsActive() && !flags.motionShake) {
        b = 0.0f;
        a = 0.0f;
    }
}

void CPlayerObject::MoveOnPath(CAISplinePath *move, CAISplinePath *look, float duration) {
    pathFlags |= 0x80000;
    movePath = move;
    lookPath = look;
    pathParameter = 0.0f;
    pathRate = (1.0f / duration) * 0.016683351f;
}

void CPlayerObject::StopPath() {
    pathFlags &= ~0x80000;
}

static void EvaluateSplinePath(CAISplinePath *path, float parameter, CVector3 &out) {
    float scaled = parameter * path->lastSegment;
    int index = (int)scaled;
    path->segments[index].Expand(scaled - index, out);
}

static void EvaluateSplineTangent(CAISplinePath *path, float parameter, CVector3 &out) {
    float scaled = parameter * path->lastSegment;
    int index = (int)scaled;
    path->segments[index].ExpandDerivative(scaled - index, out);
}

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (length != 0.0f) {
        float scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
    }
}

static inline void SetScaled2(CVector3 &r, const CVector3 &v, float s) {
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
}

static inline void SetSum(CVector3 &r, const CVector3 &a, const CVector3 &b) {
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
}

static inline void SetCross2(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    CVector3 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    out.x = r.x;
    out.y = r.y;
    out.z = r.z;
}

void CPlayerObject::UpdateMovePath(float dt) {
    if (pathFlags & 0x80000) {
        float t = pathParameter + 0.5f * pathRate * dt;
        pathParameter += pathRate * dt;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) {
            pathFlags &= ~0x80000;
            t = 1.0f;
        }
        CVector3 target;
        if (movePath) EvaluateSplinePath(movePath, t, target);
        else {
            CVector3 step;
            SetScaled2(step, velocity, dt);
            SetSum(target, position, step);
        }
        SetSub(velocity, target, position);
        velocity *= 1.0f / dt;
        CVector3 front;
        if (lookPath && lookPath == movePath) {
            EvaluateSplineTangent(lookPath, t, front);
            Normalize(front);
        } else if (lookPath) {
            CVector3 next;
            EvaluateSplinePath(lookPath, t, next);
            SetSub(front, next, target);
            Normalize(front);
        } else {
            return;
        }
        CVector3 up(0.0f, 0.0f, 1.0f);
        CVector3 right;
        SetCross2(right, front, up);
        Normalize(right);
        SetCross2(up, right, front);
        Normalize(up);
        CMatrix matrix;
        float unused;
        matrix.SetRight(right);
        matrix.SetUp(up);
        matrix.SetFront(front);
        matrix.ToEulerXYZ(pitch, unused, yaw);
    }
}

void CPlayerObject::SetScript(BSObject *object) {
    script = object;
    for (WeaponMap::iterator it = weaponMap.begin(); it != weaponMap.end(); ++it) {
        CPlayerWeaponObject *weapon = it->second;
        if (weapon) ((CAnimObject *)weapon)->SetScript(object);
    }
}

void CPlayerObject::TriggerScriptEvent(int event, void *data, bool flag) {
    if (script) BSObjectTriggerEvent(script, event, data, 0, flag);
}

void CPlayerObject::SetClimbingState(bool climbing) {
    pathBits.climbing = climbing;
    if (pathBits.climbing) pathBits.climbCleared = 0;
}

void CPlayerObject::SetFallingDamageState(bool enabled) { flags.fallingDamage = enabled; }

void CPlayerObject::FireMyWeapon(float value) {
    if (GetCurrentPlayerWeapon()) {
        CPlayerWeaponObject *weapon = GetCurrentPlayerWeapon();
        float yawKick = weapon->recoilYaw;
        float pitchKick = weapon->recoilPitch;
        recoilPitch += pitchKick;
        recoilYaw += yawKick;
    }
    GetCurrentWeapon()->Shoot((EWeaponShootType)0, value, -1.0f);
}

void CPlayerObject::SetZoom(float zoom) {
    float low = 5.0f;
    if (pathBits.meleeImmune && (mountedGun->flags & 0x80000))
        low = MathFunClamp(35.0f / mountedGun->zoomFov, low, 35.0f);
    if (__builtin_fabsf(zoom) > 0.0f) {
        targetFov = zoom;
        targetFov = MathFunClamp(zoom, low, 35.0f);
    }
    TransitionFOV(targetFov, 2100.0f);
}

int CPlayerObject::GetNumGrenades() const {
    if (!thrownWeapon) return 0;
    int count = thrownWeapon->reserveAmmo + thrownWeapon->loadedAmmo;
    return (unsigned short)count;
}

void CPlayerObject::ThrowGrenade(float value) { thrownWeapon->Shoot((EWeaponShootType)2, value, -1.0f); }

typedef CAttachableObject::AttachMesh GunMesh;

// Descriptive setters; the flag words are written from a bool register.
static inline void SetDisabled(CHierObject &object, bool disabled) {
    object.hierFlags.disabled = disabled;
}

static inline void SetMountedGun(CHierObject &object, bool mounted) {
    object.hierFlags.mountedGun = mounted;
}

void CPlayerObject::SetUsingMountedMachineGun(bool use, CStaticObject *gun) {
    if (use && !pathBits.meleeImmune && !pathBits.bit11) {
        mountedGun = (MountedGunView *)gun;
        pathBits.bit12 = ((ISceneNode *)gun)->AsHierObject() != 0;
        if (pathBits.bit12) {
            CHierObject *hier = ((ISceneNode *)gun)->AsHierObject();
            CStaticObject *sub = 0;
            bool found = false;
            for (int i = 0; i < 20 && !found; ++i) {
                sub = hier->GetSubObject(i);
                if (sub) {
                    GunMesh *mesh = *((CAttachableObject *)sub)->Mesh();
                    int count = mesh->nodeCount;
                    GunMesh::Node *node = mesh->nodes;
                    for (int j = 0; j < count; ++j, ++node) {
                        if (node->id == 0x48c00881) {
                            found = true;
                            break;
                        }
                    }
                }
            }
            mmgHierarchy = hier;
            mountedGun = (MountedGunView *)sub;
            TriggerObject *trigger = ((BSObject *)((ISceneNode *)sub)->GetScriptObject())->nativeObject;
            flags.mmgFreeDown = trigger->GetBool("MMGDontRestrictAimDown");
            flags.mmgRotateWithMech = trigger->GetBool("MMGRotatesWithMech");
            SetDisabled(*mmgHierarchy, true);
            SetMountedGun(*(CHierObject *)sub, true);
            CMatrix mount;
            mount = ((CHierObject *)sub)->inheritedMatrix;
            mmgDirection = mount.GetFront();
        } else {
            mmgHierarchy = 0;
            flags.mmgFreeDown = 0;
            flags.mmgRotateWithMech = 0;
        }

        GunMesh **mesh = ((CAttachableObject *)mountedGun)->Mesh();
        BSObject *object = (BSObject *)((ISceneNode *)mountedGun)->GetScriptObject();
        TriggerObject *trigger = object->nativeObject;
        mmgPitchLimit = trigger->GetFloat("MaxVerticleAngle") * 0.01745329425f;
        mmgYawLimit = trigger->GetFloat("MaxHorizontalAngle") * 0.01745329425f;
        if (g_bInMultiplayerMode) {
            mmgPitchLimit = MathFunClamp(mmgPitchLimit, 0.0f, 0.7853982449f);
            mmgYawLimit = MathFunClamp(mmgYawLimit, 0.0f, 0.7853982449f);
        }
        flags.flag24 = 0;
        if (trigger->GetBool("Turret")) {
            mountedWeapon = turretWeapon;
            pathBits.bit10 = 1;
            mmgTurnScale = trigger->GetFloat("TurretTurnScale");
        } else {
            pathBits.bit10 = 0;
            mmgTurnScale = 1.0f;
            if (trigger->GetChildType() == (int)0xf6798fe8)
                mountedWeapon = (CWeapon *)field_e90;
            else
                mountedWeapon = (CWeapon *)field_e8c;
        }

        mmgSavedProperties = mountedWeapon->properties;
        mmgSavedRate = mountedWeapon->properties->refireRate;
        mmgSavedBullet = mountedWeapon->properties->bulletIndex;
        int crc = GetStringCRC(trigger->GetString("PlayerUseProperties"));
        int index = 0;
        WeaponProperties *properties = g_WeaponFactory.GetWeaponPropertiesByCRC(crc, &index);
        if (properties)
            mountedWeapon->properties = properties;
        if (object->nativeObject->GetBool("OverrideFirerate"))
            mountedWeapon->properties->refireRate = trigger->GetInt("Firerate");
        if (object->nativeObject->GetBool("OverrideBullets")) {
            int bullet = g_BulletFactory.GetBulletByCRC(GetStringCRC(trigger->GetString("BulletName")));
            if (bullet >= 0)
                mountedWeapon->properties->bulletIndex = bullet;
        }
        int muzzle = object->nativeObject->GetCRC("MuzzleParticle");
        field_fc4 = 1;
        if (!muzzle)
            mmgMuzzleParticle = GetStringCRC("Muzzle_puff_MG");
        float scale = object->nativeObject->GetFloat("MuzzleFlashScale");
        if (scale > 0.0f)
            mmgMuzzleScale.Set(scale, scale, scale);
        else
            mmgMuzzleScale.Set(1.0f, 1.0f, 1.0f);

        pathBits.bit11 = 1;
        int count = (*mesh)->nodeCount;
        GunMesh::Node *node = (*mesh)->nodes;
        flags.bit19 = 0;
        flags.bit18 = 0;
        flags.bit17 = 0;
        bool found = false;
        for (int j = 0; j < count; ++j, ++node) {
            if (node->id == (int)0xe6e804d5) {
                if (!found)
                    mountedOffset = node->matrix;
                else {
                    mountedOffsetAlt = node->matrix;
                    flags.bit18 = 1;
                }
                found = true;
            } else if (node->id == 0x48c00881) {
                mountedPlayerOffset = node->matrix;
                if (g_bInMultiplayerMode && g_NumPlayers == 2)
                    mountedPlayerOffset.Translate(CVector3(0.0f, 0.0f, -0.03f));
            } else if (node->id == 0x11bc0f1f) {
                mmgShellOffset = node->matrix;
                flags.bit19 = 1;
            }
        }

        collisionId = (EClsnId)21;
        if (!pathBits.bit12) {
            mmgSavedId = ((ISceneNode *)mountedGun)->GetCollisionId();
            ((ISceneNode *)mountedGun)->SetCollisionId((EClsnId)22);
            mountedSaved = localToWorld;
        } else {
            CVector3 offset;
            ((ISceneNode *)mmgHierarchy)->GetPosition(offset);
            offset -= localToWorld.GetPos();
            mountedSaved = localToWorld;
            mountedSaved.SetPos(offset);
            mmgSavedId = ((ISceneNode *)mmgHierarchy)->GetCollisionId();
            ((ISceneNode *)mmgHierarchy)->SetCollisionId((EClsnId)22);
        }
        if (field_e88 != (int)mountedGun) {
            mountedWeapon->DoneReloading();
            mountedWeapon->field_310 = 0.0f;
        }
        field_e88 = (int)mountedGun;
        field_1000 = SearchForClosestMachineGun((ISceneNode *)this, 10.0f);
        if (field_1000 >= 0) {
            if (g_pMGTriggerObject[field_1000].positionTrigger == object->nativeObject) {
                if (IsMGUsed(g_pMGTriggerObject[field_1000].sourceTrigger)) {
                    field_1000 = -1;
                    BSObjectTriggerEvent(script, 170, 0, 0, true);
                } else {
                    MarkMGAsUsed(g_pMGTriggerObject[field_1000].sourceTrigger, true);
                }
            } else {
                field_1000 = -1;
            }
        }
    } else if (!use && (pathBits.meleeImmune || pathBits.bit11)) {
        if (field_1000 >= 0) {
            MarkMGAsUsed(g_pMGTriggerObject[field_1000].sourceTrigger, false);
            field_1000 = -1;
        }
        flags.bit19 = 0;
        mountedWeapon->Shoot((EWeaponShootType)1, 0.0f, -1.0f);
        if (currentWeapon) {
            if (g_bInMultiplayerMode) {
                CSoldierObject *soldier = (CSoldierObject *)body;
                int slot = soldier->GetAttachPoint("rt_hand");
                soldier->attachSlots[slot].active = 1;
            }
            CPlayerWeaponObject *weapon = currentWeapon;
            weapon->visible = 1;
            weapon->SetDrawDelay(1);
        }

        if (!pathBits.bit12) {
            if (!pathBits.bit11) {
                CVector3 position(0.0f, 0.0f, 0.01f);
                position += mountedSaved.GetPos();
                float roll;
                localToWorld.ToEulerXYZ(pitch, roll, yaw);
                pitch = MathFunClamp(pitch, -1.45f, 1.45f);
                localToWorld.BuildRotZ(yaw);
                localToWorld.SetPos(position);
                CMatrix view;
                cameraOffset = CAMERA_STAND_OFFSET;
                cameraMatrix.BuildTrans(cameraOffset);
                RotatePitch(cameraMatrix, pitch);
                MultiplyRows(view.row, cameraMatrix, localToWorld);
                CCamera &eye = camera;
                eye.CCamera::SetTMLocalToWorld(view);
                eye.CCamera::AttemptUpdate(1.0f);
            }
            ((ISceneNode *)mountedGun)->SetCollisionId(mmgSavedId);
            CMatrix mount;
            ((BSObject *)((ISceneNode *)mountedGun)->GetScriptObject())->nativeObject->GetMatrix(mount);
            ((IMovingSceneNode *)mountedGun)->SetTMLocalToWorld(mount);
        } else {
            if (!pathBits.bit11) {
                CVector3 position;
                ((ISceneNode *)mmgHierarchy)->GetPosition(position);
                position -= mountedSaved.GetPos();
                position += CVector3(0.0f, 0.0f, 0.01f);
                float roll;
                localToWorld.ToEulerXYZ(pitch, roll, yaw);
                pitch = MathFunClamp(pitch, -1.45f, 1.45f);
                localToWorld.BuildRotZ(yaw);
                localToWorld.SetPos(position);
                CMatrix view;
                cameraOffset = CAMERA_STAND_OFFSET;
                cameraMatrix.BuildTrans(cameraOffset);
                RotatePitch(cameraMatrix, pitch);
                MultiplyRows(view.row, cameraMatrix, localToWorld);
                CCamera &eye = camera;
                eye.CCamera::SetTMLocalToWorld(view);
                eye.CCamera::AttemptUpdate(1.0f);
            }
            ((ISceneNode *)mmgHierarchy)->SetCollisionId(mmgSavedId);
            SetDisabled(*mmgHierarchy, false);
            CHierObject *hier = ((ISceneNode *)mountedGun)->AsHierObject();
            SetMountedGun(*hier, false);
            CQuaternion identity;
            identity.Set(0.0f, 0.0f, 0.0f, 1.0f);
            hier->SetRotation(identity);
        }
        mountedWeapon->properties = mmgSavedProperties;
        mountedWeapon->properties->refireRate = mmgSavedRate;
        mountedWeapon->properties->bulletIndex = mmgSavedBullet;
        collisionId = (EClsnId)1;
        pathBits.bit11 = 0;
        pathBits.meleeImmune = 0;
        field_e20 = field_e1c = 0.0f;
        if (mountedWeapon == turretWeapon)
            BSObjectTriggerEvent(script, 23, 0, 0, true);
        mountedWeapon = 0;
    }
}

void CPlayerObject::SetDetonationTimeForPlayerTurret(float time) { turretWeapon->shootValue2 = time; }

void CPlayerObject::EnterLightVolume(BPDLightVolume *volume) {
    for (WeaponMap::iterator it = weaponMap.begin(); it != weaponMap.end(); ++it)
        ((IMovingSceneNode *)it->second)->EnterLightVolume(volume);
    if (body) ((IMovingSceneNode *)body)->EnterLightVolume(volume);
}

void CPlayerObject::ExitLightVolume(BPDLightVolume *volume) {
    for (WeaponMap::iterator it = weaponMap.begin(); it != weaponMap.end(); ++it)
        ((IMovingSceneNode *)it->second)->ExitLightVolume(volume);
    if (body) ((IMovingSceneNode *)body)->ExitLightVolume(volume);
}

void CPlayerObject::SetLightVolumeTransitionDuration(float duration) {
    for (WeaponMap::iterator it = weaponMap.begin(); it != weaponMap.end(); ++it)
        ((IMovingSceneNode *)it->second)->SetLightVolumeTransitionDuration(duration);
    if (body) ((IMovingSceneNode *)body)->SetLightVolumeTransitionDuration(duration);
}

void CPlayerObject::StartDeathSequence() {
    if (field_dc0 != 0.0f) return;
    collisionId = (EClsnId)25;
    flags.headingOverride = 1;
    if (currentWeapon) {
        currentWeapon->Shoot((EWeaponShootType)1, 0);
        bool visible = false;
        CPlayerWeaponObject *held = currentWeapon;
        held->visible = visible;
        held->SetDrawDelay(1);
        currentWeapon->weapon->muzzleFlashStatus = visible;
        if (currentWeapon->weapon) currentWeapon->weapon->field_310 = 0.0f;
    }
    field_dc0 = 180.0f;
    flags.pitchWhileMounted = 0;
    BeginCrouch();
    if (!g_bInMultiplayerMode) CFader::FadeOut(CFader::BLACK, 180.0f);
    deathYaw = yaw;
    deathPitch = pitch;
}

void CPlayerObject::UpdateDeathSequence(float dt) {
    float time = field_dc0 * 0.00555555569f;
    float left = 1.0f - time;
    float yawStep = 0.05f * cosf(left * 7.85398197f) * dt;
    float pitchStep = cosf(3.14159265f / (left + 0.5f)) * 0.035f / (left + left + 1.0f) * dt;
    field_dc0 -= dt;
    if (!g_bInMultiplayerMode) {
        yaw += yawStep;
        pitch -= pitchStep;
    } else {
        CMatrix look;
        CVector3 front = look.GetFront();
        float angle = atan2f(front.x, front.y);
        yaw = (angle - deathYaw) * left + deathYaw;
        pitch = (front.z * -3.14159265f - deathPitch) * left + deathPitch;
    }
    if (field_dc0 <= 0.0f) {
        field_dc0 = 0.0f;
        ((ISceneNode *)this)->TriggerScriptEvent(121, 0, false);
    } else if (!g_bInMultiplayerMode && !g_bCoopMultiplayer) {
        SoundSetMasterVolume((int)(time * 127.0f));
    }
}

void CPlayerObject::TransitionFOV(float target, float rate) {
    if (fov != target) {
        fovTarget = target;
        if (target < fov) fovRate = -rate;
        else fovRate = rate;
    }
}

void CPlayerObject::SetFinishedLevelData() {
    SCoreGameSettings *profile = g_GameSettings.profile;
    if (profile->saveData.levelWon) {
        int mission = profile->saveData.mission;
        int level = profile->saveData.level;
        g_GameSettings.SetPlayersFinishedLevelSuccessfully(mission, level);
        g_GameSettings.SetPlayersFinishedLevelHealth(mission, level, *(float *)script->gameObject->GetScriptData());
    }
}

void CPlayerObject::StoreSaveData() {
    g_GameSettings.SetCurrentHealth(*(float *)script->gameObject->GetScriptData(), playerIndex);
    g_GameSettings.SetCurrentWeapon(GetCurrentWeapon(), playerIndex);
    for (WeaponMap::iterator it = weaponMap.begin(); it != weaponMap.end(); ++it) {
        CWeapon *weapon = (*it).second->weapon;
        g_GameSettings.SetCurrentAmmo((*it).first, weapon->loadedAmmo, weapon->reserveAmmo, playerIndex);
        g_GameSettings.SetIfCurrentWeaponSelectable((*it).first, (*it).second->IsSelectable(), playerIndex);
    }
    if (thrownWeapon) g_GameSettings.SetCurrentAmmo(thrownWeapon->crc, thrownWeapon->loadedAmmo, thrownWeapon->reserveAmmo, playerIndex);
}

void CPlayerObject::RestoreSaveData() {
    float *health = (float *)script->gameObject->GetScriptData();
    *health = g_GameSettings.GetCurrentHealth(playerIndex);
    int current;
    g_GameSettings.GetCurrentWeapon(current, playerIndex);
    for (WeaponMap::iterator it = weaponMap.begin(); it != weaponMap.end(); ++it) {
        unsigned int loaded, reserve;
        g_GameSettings.GetCurrentAmmo((*it).first, loaded, reserve, playerIndex);
        (*it).second->SetAmmo(loaded, reserve);
        int selectable = g_GameSettings.GetIfCurrentWeaponSelectable((*it).first, playerIndex);
        CPlayerWeaponObject *object = GetWeaponByCRC((*it).first);
        if (object) {
            object->enabled = selectable;
            if (object->IsSelectable() && (*it).first == current) {
                CycleWeapon(1, (*it).first);
                object->state = 3;
                ((ISceneNode *)this)->TriggerScriptEvent(164, (void *)(*it).first, false);
            }
        }
    }
    if (thrownWeapon) {
        unsigned int loaded, reserve;
        g_GameSettings.GetCurrentAmmo(thrownWeapon->crc, loaded, reserve, playerIndex);
        thrownWeapon->SetAmmo(loaded, reserve);
        int total = loaded + reserve;
        ((ISceneNode *)this)->TriggerScriptEvent(25, (void *)total, false);
    }
}

void CPlayerObject::ResetGrenadeCount(int count) {
    if (thrownWeapon) {
        thrownWeapon->Empty();
        thrownWeapon->AddAmo(count);
        thrownWeapon->DoneReloading();
    }
}

void CPlayerObject::BeginStand() {
    pathFlags = (pathFlags & ~0x400000) | 0x200000;
    field_28c = 0.0400000028f;
}

void CPlayerObject::BeginCrouch() {
    if (flags.canCrouch) {
        pathFlags |= 0x600000;
        field_28c = -0.0400000028f;
    }
}

// Vector helpers are descriptive; the component stores and the temporary follow the original.
static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline void TransformVector2(CVector3 &out, const CMatrix &m, const CVector3 &v) {
    CVector3 result;
    result.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x;
    result.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y;
    result.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z;
    out = result;
}

void CPlayerObject::PeekLeftRight() {
    if (pathBits.binoculars)
        return;
    float peek = (1.0f / 127.0f) * g_inputMgr.GetValue((unsigned char)playerIndex, 7);
    pathBits.peekStarted = 0;
    if ((float)fabs(peek) > 0.01f) {
        if (!pathBits.peeking) {
            if (!pathBits.peekAllowed)
                return;
            pathBits.peekStarted = 1;
        }
        pathBits.peeking = 1;
    } else {
        if (pathBits.peeking)
            localToWorld.SetPos(peekBase);
        pathBits.peeking = 0;
    }

    peekRight = localToWorld.GetRight();
    peekYaw = yaw;
    CVector3 target;
    Scale(target, peekRight, peek);
    target += peekBase;
    CVector3 direction;
    Subtract(direction, target, localToWorld.GetPos());
    direction.z = 0.0f;
    float length = sqrtf(direction.LengthSquaredXY());
    if (length > 0.1f)
        direction *= 0.04170838f / length;
    else
        direction *= 0.04170838f;

    CMatrix inverse;
    inverse.FastInverse(localToWorld);
    CVector3 local;
    TransformVector2(local, inverse, direction);
    acceleration.x = local.x;
    acceleration.y = local.y;
}

void CPlayerObject::PeekUp(float height) { field_28c = (height * 1.1f - field_270) * 0.4170837998f; }

void CPlayerObject::DuckDown(float height) {
    if (flags.canCrouch) field_28c = ((1.0f - height) * 1.1f - field_270) * 0.4170837998f;
}

// Inferred: every footstep event is filled through one inline that takes it by reference.
static inline void SetStep(OpCodesSoundEvent &event, int surface, float value28 = 0.0f) {
    event.field_2c = surface;
    event.field_38 = 1;
    event.field_24 = 0;
    event.field_28 = value28;
}

static inline void SetCode(OpCodesSoundEvent &event, int code) { event.field_30 = code; }

void CPlayerObject::PlaySounds(bool moving, bool start, float landSpeed, float dt) {
    if (!surfaceSound)
        surfaceSound = 40;
    if (start) {
        OpCodesSoundEvent event;
        SetStep(event, surfaceSound);
        SetCode(event, 0);
        event.SendEvent();
    }
    if (landSpeed > 0.25f) {
        if (landSpeed > 4.0f) {
            field_10c2 = 10;
            OpCodesSoundEvent event;
            SetStep(event, surfaceSound);
            SetCode(event, 18);
            event.SendEvent();
            event.SendEvent();
            SetCode(event, 9);
            event.SendEvent();
            SetCode(event, 20);
            event.SendEvent();
        } else {
            field_10c2 = 1;
        }
        MakeNoise((ISceneNode *)this, 48, 0.5f, 1);
    }
    if (field_10c2) {
        field_10c2 -= (int)(dt + 0.5f);
        if (field_10c2 <= 0) {
            OpCodesSoundEvent event;
            SetStep(event, surfaceSound);
            SetCode(event, 9);
            event.SendEvent();
            SetCode(event, 20);
            event.SendEvent();
            field_10c2 = 0;
        }
    }

    if (g_bInMultiplayerMode)
        return;
    CVector3 horizontal = velocity;
    SetZ(horizontal, 0.0f);
    float speed = horizontal.LengthSquaredXY();
    if (pathBits.bit19 || speed < 0.00001f) {
        if (field_d50 > 0.0f && (moving || pathBits.climbing)) {
            if (!g_bCoopMultiplayer) {
                OpCodesSoundEvent event;
                SetCode(event, 4);
                SetStep(event, surfaceSound);
                event.SendEvent();
            }
            MakeNoise((ISceneNode *)this, 48, 0.0f, 1);
        }
        flags.flag27 = 1;
        field_d50 = 0.0f;
    } else {
        float scale = sqrtf(speed) / PLAYERS_VELOCITY_SOUND_RATE;
        if (scale > 1.0f)
            scale = 1.0f;
        else if (scale < 0.0f)
            scale = 0.0f;
        if (field_d50 > 0.0f) {
            field_d50 -= dt * 0.016683351f;
            if (field_d50 > 0.0f)
                return;
        }
        if (flags.flag27 || pathBits.climbing)
            field_d50 = 0.37f;
        else
            field_d50 = 1.32f - scale;
        if (moving || pathBits.climbing) {
            int code = (int)(4.0f * scale + 4.5f);
            float noise = speed + speed;
            if (!g_bCoopMultiplayer) {
                OpCodesSoundEvent event;
                SetCode(event, code);
                SetStep(event, surfaceSound);
                event.SendEvent();
            }
            flags.flag27 = 0;
            float run;
            if (!g_bInMultiplayerMode)
                run = PHYS_RUNSPEED * PHYS_RUNSPEED;
            else
                run = PHYS_RUNSPEED * PHYS_RUNSPEED * MP_SPEED_SCALE * MP_SPEED_SCALE;
            MakeNoise((ISceneNode *)this, 48, noise / run, 1);
        }
    }
}

bool CPlayerObject::IsPlayerCrouching() const {
    bool crouching = false;
    if (pathBits.meleeImmune || field_270 < 0.86f) crouching = 1;
    return crouching;
}

static inline void RotateVelocity(CVector3 &v, const CMatrix &m) {
    CVector3 result;
    result.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x;
    result.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y;
    result.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z;
    v = result;
}

void CPlayerObject::EjectMountedMGShell() {
    CThrownObject *shell = CreateSpecialThrownObject(0, 0x357a1c01, -1);
    if (!shell)
        return;
    IMovingSceneNode *node = (IMovingSceneNode *)shell;
    node->SetCollisionId((EClsnId)-1);
    CMatrix world;
    ((ISceneNode *)mountedGun)->GetTMLocalToWorld(world);
    PreMultiply(world, mmgShellOffset);

    float x = MathFunRandomReal(-0.5f, 0.5f);
    float y = MathFunRandomReal(-0.5f, 0.5f);
    float z = MathFunRandomReal(-0.5f, 0.5f);
    float vx = MathFunRandomReal(2.0f, 2.5f) * 0.01668335125f;
    float vy = MathFunRandomReal(0.0f, 0.5f) * 0.01668335125f;
    float vz = MathFunRandomReal(1.0f, 2.0f) * 0.01668335125f;
    CVector3 velocity(vx, vy, vz);
    RotateVelocity(velocity, world);
    node->SetPosition(world.GetPos());
    shell->SetVelocity(velocity);

    CMatrix orientation(world);
    RotatePitch(orientation, x);
    RotateRoll(orientation, y);
    RotateYaw(orientation, z);
    shell->rollOrientation.SetFromMatrix(orientation);
    node->BeginUpdate(1.0f);
}

void CPlayerObject::SetHideWeapon(bool hide) {
    if (flags.hideWeapon) {
        if (!hide) ((ISceneNode *)this)->TriggerScriptEvent(259, 0, false);
    } else if (hide) {
        ((ISceneNode *)this)->TriggerScriptEvent(258, 0, false);
    }
    flags.hideWeapon = hide;
}

static bool RemovedFunction2(float x) { return x == 1.0f || x == 5.0f; }

static bool RemovedFunction3(float x) {
    return x == 1.0f || x == 0.5f || x == 2.5f || x == 0.0f || x == 100.0f || x == 50.0f;
}

static float RemovedFunction4() { return 1.0f; }

void CPlayerObject::AimAdjust::Enable() {
    active = 1;
    int zero = 0;
    node.Assign((ISubject *)zero);
    field_40 = zero;
    UpdateTarget(g_camera);
}

static inline float NormalizeXY2(CVector3 &v) {
    v.z = 0.0f;
    float length = sqrtf(v.x * v.x + v.y * v.y);
    if (length != 0.0f) {
        float inverse = 1.0f / length;
        v.x *= inverse;
        v.y *= inverse;
        v.z *= inverse;
    }
    return length;
}

static inline float LengthSquared(const CVector3 &v) {
    float sum = v.x * v.x + v.y * v.y;
    sum += v.z * v.z;
    return sum;
}

void CPlayerObject::AimAdjust::UpdatePlayer(float &yaw, float &pitch, const CCamera &camera) {
    if (!active) return;
    CVector3 direction = target;
    CVector3 eye;
    camera.GetPosition(eye);
    direction -= eye;
    if (LengthSquared(direction) < 25.0f) return;
    CVector3 look;
    camera.GetUpward(look);
    NormalizeV(direction);
    float dot = Dot(look, direction);
    NormalizeXY2(direction);
    CVector3 front;
    camera.GetForward(front);
    CVector3 right;
    camera.GetRightward(right);
    NormalizeXY2(front);
    NormalizeXY2(right);
    float ahead = Dot(direction, front);
    float side = Dot(direction, right);
    yaw = atan2f(side, ahead);
    pitch = asinf(dot);
}

void CPlayerObject::AimAdjust::UpdateTarget(const CCamera &camera) {
    if (!active) return;
    const float reach = 200.0f;
    CVector3 offset;
    camera.GetForward(offset);
    offset *= reach;
    CVector3 eye;
    camera.GetPosition(eye);
    CVector3 end = eye;
    end += offset;
    CLine3 line(eye, end);
    if (!node.GetSubject()) {
        ISubject *ally = 0;
        const float nearestT = 0.005f;
        float bestEnemy = 10.0f;
        float bestAlly = bestEnemy;
        BSGO_Basic *head = g_pGermanList;
        if (head) for (BSGO_Basic *object = head; object; object = object->next) {
            CSoldierObject *soldier = (CSoldierObject *)object->GetSceneNode();
            if (!soldier) continue;
            int friendly = 1;
            if (((ISceneNode *)soldier)->GetAIObject()->team == 2) friendly = 0;
            if (((ISceneNode *)soldier)->GetAIObject()->GetAIStatusVar((aistatus_var)0) <= 0) continue;
            CVector3 position;
            ((ISceneNode *)soldier)->GetPosition(position);
            CVector3 nearest;
            float t;
            line.GetProjection(position, nearest, t);
            if (t < nearestT || t > 1.0f) continue;
            position -= nearest;
            float distance = sqrtf(position.x * position.x + position.y * position.y + position.z * position.z);
            if (friendly) {
                if (distance >= bestAlly) continue;
                bestAlly = distance;
                ally = (ISubject *)soldier;
                field_40 = 1;
                target = nearest;
            } else {
                if (distance >= bestEnemy) continue;
                bestEnemy = distance;
                node.Assign((ISubject *)soldier);
                field_40 = 1;
                target = nearest;
            }
        }
        if (!node.GetSubject() && ally) {
            node.Assign(ally);
        }
    }
    if (!field_40) {
        IVolume *world = (IVolume *)((ISceneNode *)g_scene.world)->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
        CVolFiber fiber(line);
        CCollision collision;
        CCDBObject::DisablePassThru(true);
        int result = world->TestCollision(fiber, collision, false);
        CCDBObject::DisablePassThru(false);
        if (result != 1) offset *= collision.depth;
        else offset *= 0.25f;
        SetSum(target, eye, offset);
        lastTarget = target;
        field_40 = 1;
    } else {
        CVector3 position = lastTarget;
        float t;
        CVector3 *aim;
        if (node) {
            if (node->GetAIObject()->GetAIStatusVar((aistatus_var)0) <= 0) {
                node.Assign(0);
                field_40 = 0;
                return;
            }
            node->GetPosition(position);
        }
        aim = &target;
        line.GetProjection(position, *aim, t);
        if (t >= 0.005f && t <= 1.0f) {
            CVector3 away;
            SetSub(away, position, *aim);
            if (away.x * away.x + away.y * away.y + away.z * away.z <= 400.0f) return;
        }
        field_40 = 0;
        node.Assign(0);
    }
}

void CPlayerObject::LookAtTarget::Enable(ISceneNode *target, float duration) {
    if (target) {
        node.Assign(target);
        time = duration;
        active = 1;
    } else {
        active = 0;
    }
}

void CPlayerObject::LookAtTarget::Enable(const CVector3 &position, float duration) {
    int zero = 0;
    node.Assign((ISubject *)zero);
    time = duration;
    target = position;
    active = 1;
}

static inline float MaxTime(float remaining, float step) {
    if (remaining < step)
        remaining = step;
    return remaining;
}

// Component stores into a temporary, as in PeekLeftRight; helper names descriptive.
static inline void TransformPoint(CVector3 &out, const CMatrix &m, const CVector3 &v) {
    CVector3 r;
    r.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x + m.row[3].x;
    r.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y + m.row[3].y;
    r.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z + m.row[3].z;
    out = r;
}

static inline void Normalize2(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

void CPlayerObject::LookAtTarget::UpdatePlayer(const CMatrix &world, float &yaw, float &pitch, float dt) {
    if (!active || time <= 0.0f)
        return;
    float duration = MaxTime(time, dt);
    time -= dt;
    float fraction = dt / duration;
    CMatrix eye;
    eye.BuildTrans(g_CameraOffset);
    RotatePitch(eye, pitch);
    CMatrix view;
    MultiplyRows(view.row, eye, world);
    bool tracking = true;
    if (!node.GetSubject()) tracking = false;
    if (tracking)
        node->GetPosition(target);
    CMatrix inverse;
    inverse.FastInverse(view);
    inverse.Orthonormalize();

    CVector3 direction;
    TransformPoint(direction, inverse, target);
    Normalize2(direction);
    float z = direction.z;
    direction.z = 0.0f;
    float length = sqrtf(direction.LengthSquaredXY());
    if (length != 0.0f) direction *= 1.0f / length;
    float angle = atan2f(direction.x, direction.y);
    float elevation = asinf(z);
    angle *= fraction;
    elevation *= fraction;
    yaw -= angle;
    pitch -= elevation;
}

CPlayerObject::CCameraShake::CCameraShake() : current(0.0f), target(0.0f), field_0c(0.0f), fadeTime(0.0f), duration(0.0f), elapsed(0.0f), rate(0.0f) {}

void CPlayerObject::CCameraShake::SetShake(float intensity, float rise, float fade, float seconds) {
    if (seconds < 0.0f || seconds > 100000.0f) {
        char message[256];
        sprintf(message, "Specified duration must be between 0 and %f -- %f specified\n", 100000.0, seconds);
        seconds = 0.0f;
    }
    intensity += intensity;
    if (seconds < rise) seconds = rise;
    target = intensity;
    if (rise < 1.0f) rise = 1.0f;
    if (fade < 1.0f) fadeTime = 1.0f;
    else fadeTime = fade;
    duration = seconds;
    elapsed = 0.0f;
    if (current > 0.0f) scale = 1.0f / current;
    else scale = 1.0f;
    rate = (target - current) / rise;
}

void CPlayerObject::CCameraShake::SetShake(float intensity, float rampTime) { SetShake(intensity, rampTime, 0.0f, 100000.0f); }

void CPlayerObject::CCameraShake::Evaluate(float &x, float &y) {
    float amplitude = current * 0.25f;
    y += MathFunRandomReal(-amplitude, amplitude);
    x += MathFunRandomReal(-amplitude, amplitude);
    if (rate < 0.0f) {
        float s = scale * current;
        y *= s;
        x *= s;
    }
}

void CPlayerObject::CCameraShake::Update(float dt) {
    if (rate != 0.0f) {
        current += rate * dt;
        if ((rate < 0.0f && current < target) || (rate > 0.0f && current > target)) {
            current = target;
            rate = 0.0f;
        }
    } else if (duration != 100000.0f && elapsed > duration) {
        SetShake(0.0f, fadeTime);
        return;
    }
    elapsed += dt;
}

void CPlayerObject::SetHealthMax() {
    float *health = (float *)((BSObject *)((ISceneNode *)this)->GetScriptObject())->gameObject->GetScriptData();
    SMPPlayerSlot *slots = g_GameSettings.profile->players;
    *health = (float)slots[playerIndex].data.maxHealth;
}

float CPlayerObject::GetHitpoints() const {
    BSObject *object = (BSObject *)((const ISceneNode *)this)->GetScriptObject();
    return *(float *)object->gameObject->GetScriptData();
}

void CPlayerObject::SetMPShotLocation(BS_STRUCT_HitByBulletInfo_struct *info) {
    if (info->damage != 0.0f && *(float *)script->gameObject->GetScriptData() > 0.0f) {
        int location;
        switch (info->location) {
        case 3:
        case 4:
        case 5:
            location = 1;
            break;
        case 6:
        case 7:
        case 8:
            location = 2;
            break;
        case 13:
        case 14:
        case 15:
            location = 4;
            break;
        case 16:
        case 17:
        case 18:
            location = 5;
            break;
        case 19:
        case 20:
            location = 6;
            break;
        case 0:
        case 1:
            location = 0;
            break;
        case 2:
        case 9:
        case 10:
        case 11:
        case 12:
            location = 3;
            break;
        default:
            location = 3;
            break;
        }
    }
}

float CPlayerObject::GetHeading() {
    if (flags.headingOverride) return mountedHeading;
    return yaw;
}

void CPlayerObject::DropMPDumpObject() {
    if (currentWeapon) {
        CWeapon *weapon = currentWeapon->weapon;
        int reserve = weapon->reserveAmmo;
        int loaded = weapon->loadedAmmo;
        CreateDumpObject(localToWorld, weapon->properties->crc, false, 0, reserve + loaded, (EPowerupType)3);
    }
}

CPlayerWeaponObject *CPlayerObject::AddPlayerWeapon(int crc) {
    CPlayerWeaponObject *object = 0;
    if (weaponMap.find(crc) == weaponMap.end()) {
        object = (CPlayerWeaponObject *)g_AnimObjFactory.AllocateObject(crc, WeaponClass);
        if (object) {
            object->Init(crc, 0, this);
            object->enabled = 0;
            ((CAnimObject *)object)->SetLocalBoundingVolume((ISceneNode::EVolumeType)3, &localBoxVolume);
            ((CAnimObject *)object)->SetWorldBoundingVolume((ISceneNode::EVolumeType)3, &worldBoxVolume);
            (weaponMap)[crc] = object;
            if (!weaponList) {
                weaponList = object;
                object->previous = object;
                object->next = object;
            } else {
                CPlayerWeaponObject *entry = weaponList;
                int order = object->weapon->properties->weaponType;
                int first = entry->weapon->properties->weaponType;
                if (order < first) {
                    object->previous = entry->previous;
                    object->next = entry;
                    entry->previous->next = object;
                    entry->previous = object;
                    weaponList = object;
                } else if (order > entry->previous->weapon->properties->weaponType) {
                    object->next = entry;
                    object->previous = entry->previous;
                    entry->previous = object;
                    object->previous->next = object;
                } else {
                    if (order > first) {
                        do entry = entry->next;
                        while (order > entry->weapon->properties->weaponType);
                    }
                    CPlayerWeaponObject *before = entry->previous;
                    entry->previous = object;
                    before->next = object;
                    object->previous = before;
                    object->next = entry;
                }
            }
        }
    }
    return object;
}

static inline void BuildCamera(CMatrix &local, CMatrix &world, CMatrix &transform, CPlayerObject::TargetFind *self) {
    local.BuildTrans(g_CameraOffset);
    float pitch = self->player->pitch;
    RotatePlayerView(local, CVector3(1.0f, 0.0f, 0.0f), -pitch);
    MultiplyRows(world.row, local, transform);
}

void CPlayerObject::TargetFind::DetectTargets(CMatrix &transform) {
    const float reach = 150.0f;
    const float minimum = 0.01f / reach;
    CMatrix local;
    CMatrix world;
    BuildCamera(local, world, transform, this);
    CVector3 forward = world.GetFront();
    float length = sqrtf(forward.LengthSquared());
    if (length != 0.0f)
        forward *= 1.0f / length;
    forward *= reach;
    CVector3 eye = world.GetPos();
    CVector3 end = eye;
    end += forward;
    CLine3 ray(eye, end);

    for (int i = 0; i < g_NumBotsCreated; ++i) {
        CBotObject *bot = g_BotMan.bots[i];
        if (bot->GetHealth() <= 0.0f) continue;
        CVector3 point;
        ((ISceneNode *)bot)->GetPosition(point);
        point.z += 0.6f;
        if (bot->fireBlockState == 5) point.z += 1.25f;
        else if (bot->crouching) point.z += 1.5f;
        CVector3 closest;
        float t;
        ray.GetProjection(point, closest, t);
        if (t < minimum || t > 1.0f) continue;
        CVector3 delta = point;
        delta -= closest;
        float distance = sqrtf(delta.LengthSquared());
        if (distance > 1.0f) continue;
        int team = ((IMovingSceneNode *)bot)->GetTeam();
        int ownerTeam = ((IMovingSceneNode *)this->player.GetSubject())->GetTeam();
        unsigned char flag = 2;
        if (team == ownerTeam) flag = 1;
        AddTarget((ISceneNode *)bot, point, distance * t, flag);
    }

    for (int i = 0; i < g_NumPlayers; ++i) {
        CPlayerObject *player = g_scene.GetPlayer(i);
        if (player == (CPlayerObject *)this->player.GetSubject() || player->flags.headingOverride) continue;
        CVector3 point;
        ((ISceneNode *)player)->GetPosition(point);
        point.z += 0.6f;
        CVector3 closest;
        float t;
        ray.GetProjection(point, closest, t);
        if (t < minimum || t > 1.0f) continue;
        CVector3 delta = point;
        delta -= closest;
        float distance = sqrtf(delta.LengthSquared());
        if (distance > 1.0f) continue;
        int team = ((IMovingSceneNode *)player)->GetTeam();
        int ownerTeam = ((IMovingSceneNode *)this->player.GetSubject())->GetTeam();
        unsigned char flag = 2;
        if (team == ownerTeam) flag = 1;
        AddTarget((ISceneNode *)player, point, distance * t, flag);
    }

    // All eight records participate. ClearTargets gives unused records the sentinel distance.
    _STL::sort(targets, targets + 8);
    // A single unobstructed line keeps the whole sorted list.
    for (int i = 0; i < count && targets[i].node.GetSubject(); ++i) {
        IVolume *worldVolume = (IVolume *)((ISceneNode *)g_scene.world)->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
        CLine3 line(eye, *(CVector3 *)&targets[i].position);
        CCollision collision;
        if (worldVolume->TestCollision(line, collision, false) == 1)
            return;
    }
    ClearTargets();
}

void CPlayerObject::TargetFind::Enable(CPlayerObject *player) {
    enabled = 1;
    this->player.Assign(player);
}

static inline void SetDistance(TargetInfo *targets, int index, float distance) { targets[index].distance = distance; }

int CPlayerObject::TargetFind::AddTarget(ISceneNode *node, CVector3 &position, float distance, unsigned char flag) {
    if (count > 7)
        return 0;
    SetDistance(targets, count, distance);
    targets[count].node.Assign(node);
    targets[count].flag = flag;
    targets[count].position = position;
    count++;
    return 1;
}

void CPlayerObject::TargetFind::ChooseTarget() {
    if (targets[0].distance < 9999.0f)
        chosen.Assign(targets[0].node.GetSubject());
    else
        chosen.Assign(0);
    if (chosen) {
        IMovingSceneNode *object = chosen->AsMovingNode();
        if (object) {
            if (player) {
                hudState = 2;
                ((CPlayerObject *)this->player.GetSubject())->hud.SetTarget(object->GetName());
            }
        }
    } else {
        changed = 0;
        hudState = 0;
    }
}

void CPlayerObject::TargetFind::ClearTargets() {
    for (int i = 0; i < count; i++) {
        targets[i].node.Assign(0);
        targets[i].distance = 9999.0f;
    }
    count = 0;
}

int CPlayerObject::IsInvincible() const {
    return flags.invincible || g_cheats.invincible;
}

inline void CPlayerObject::LookAtTarget::Disable() {
    active = 0;
    node.Assign(0);
}
