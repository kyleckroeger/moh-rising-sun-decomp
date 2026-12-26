// AI-assisted reconstruction from GR8E69 player_weapon_object.cpp: the weapon in the player's hands. UpdateMuzzleFlash,
// UpdateWeaponTransforms, CreateEjectedShell and DrawWeapon were compared with the CC0-1.0 Frontline sources by kyleckroeger
// and contributors. See docs/Weapons.md.
#include "profile.h"
#include <map>
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "GameObjects.h"
#include "CRC.h"
#include "FEngStandard.h"
#include "FEString.h"
#include "FESimpleImage.h"
#include "FEImage.h"
#include "PlayerObject.h"
#include "AnimObjectFactory.h"
#include "BasisRotation.h"
#include "Camera.h"
#include "DrawContext.h"
#include "GameSettings.h"
#include "LoopScreen.h"
#include "Viewport.h"
#include "MathFun.h"
#include "MatrixProduct.h"
#include "Objectives.h"
#include "ParticleClock.h"
#include "PauseMenu.h"
#include "PlacementNew.h"
#include "SceneNode.h"
#include "SceneObjects.h"
#include "StaticMesh.h"
#include "StringCRC.h"
#include "Thrown.h"
#include "Toilet.h"
#include "WeaponFactory.h"
#include <stdio.h>
#include <string.h>

class TriggerObject;
CThrownObject *CreateSpecialThrownObject(TriggerObject *, int, int);
void DebugMsg(const char *, ...);
extern "C" float tanf(float);
extern const float DEFAULT_FOV;
extern int g_bInMultiplayerMode;
extern int g_NumPlayers;
extern CStaticObject *g_pStaticObjectMuzzleFlashPlayer;

CPlayerWeaponObject *CPlayerWeaponObject::m_pPlayerWeaponFirst = 0;
EALA::Character::Skeleton::Partition CPlayerWeaponObject::m_partitionT11Hopper;

// Descriptive helpers.
static inline void CopyMatrix(CMatrix &to, const CMatrix &from) { to = from; }

static inline void PostMultiply(CMatrix &a, const CMatrix &b) {
    CMatrix::s_TempMat = a;
    a.Multiply(CMatrix::s_TempMat, b);
}

static inline void PreMultiply(CMatrix &a, const CMatrix &b) {
    CMatrix::s_TempMat = a;
    a.Multiply(b, CMatrix::s_TempMat);
}

CPlayerWeaponObject::CPlayerWeaponObject() {
    previousAnim = 0;
    nextAnim = 0;
    weapon = 0;
    localVolumeType3 = 0;
    localVolumeType0 = 0;
    worldVolumeType3 = 0;
    worldVolumeType0 = 0;
    script = 0;
    collisionId = (EClsnId)-1;
    aimOverlay = 0;
    crosshair = 0;
    muzzleFlash = 0;
    previous = 0;
    next = 0;
}

CPlayerWeaponObject::~CPlayerWeaponObject() {
    FreeAimOverlay();
    FreeCrosshair();
}

void CPlayerWeaponObject::FreeAimOverlay() {
    if (aimOverlay) {
        aimOverlay->~CSprite();
        aimOverlay = 0;
    }
}

void CPlayerWeaponObject::FreeCrosshair() {
    if (crosshair) {
        crosshair->~CSprite();
        crosshair = 0;
    }
}

void CPlayerWeaponObject::Init(int type, int index, CPlayerObject *owner) {
    player = owner;
    transform.Ident();
    aiming = 0;
    visible = 0;
    enabled = 0;
    hasMuzzleFlash = 0;
    lastReserve = -1;
    weapon = g_WeaponFactory.CreateWeapon(type, owner, index);
    g_scene.Add(*this, 0);
    muzzleFlash = 0;
    flashPosition = CVector3(0.0f, 0.0f, 0.0f);
    state = 0;
}

void CPlayerWeaponObject::Shutdown() {
    if (weapon) g_WeaponFactory.DestroyWeapon(weapon);
    g_scene.Remove(*this);
}

void CPlayerWeaponObject::UpdateMuzzleFlash() {
    if (!weapon->GetMuzzleFlashStatus() || player->pathBits.noShells)
        return;
    flashAngle = MathFunRandomReal(0.0f, 6.28f);
    float size = flashScale;
    if (!muzzleFlash)
        return;

    CMatrix scale;
    scale.BuildScale(size);
    CMatrix local(1);
    RotateRoll(local, flashAngle);
    PreMultiply(local, scale);

    CMatrix world;
    MultiplyRows(world.row, local, JointMatrices()[muzzleJoint]);
    scale.BuildScale(modelScale);
    PostMultiply(world, scale);
    PostMultiply(world, transform);
    muzzleMatrix = world;

    unsigned int effect = flashEffect;
    if (!effect)
        effect = GetStringCRC("muzzle_puff");
    IMovingSceneNode *puff = (IMovingSceneNode *)CPSManager::Create(effect, true, (eParticleSystem)0);
    if (puff)
        puff->SetTMLocalToWorld(world);
}

static inline void ScaleRows(CMatrix &m, const CVector3 &scale) {
    m.row[0].x *= scale.x;
    m.row[0].y *= scale.y;
    m.row[0].z *= scale.z;
    m.row[1].x *= scale.x;
    m.row[1].y *= scale.y;
    m.row[1].z *= scale.z;
    m.row[2].x *= scale.x;
    m.row[2].y *= scale.y;
    m.row[2].z *= scale.z;
    m.row[3].x *= scale.x;
    m.row[3].y *= scale.y;
    m.row[3].z *= scale.z;
}

void CPlayerWeaponObject::UpdateWeaponTransforms() {
    player->GetTMLocalToWorld(transform);
    CMatrix camera;
    camera = player->cameraMatrix;
    CMatrix::s_TempMat = transform;
    transform.Multiply(camera, CMatrix::s_TempMat);

    CMatrix local;
    CVector3 offset = modelOffset;
    offset.y += 1.0f;
    if (g_bInMultiplayerMode && g_NumPlayers > 2) {
        offset.x -= 0.008f;
        offset.z -= 0.06f;
    }
    local.BuildTrans(offset);
    RotatePitch(local, modelRotation.x + player->field_e58);
    RotateRoll(local, modelRotation.y);
    RotateYaw(local, modelRotation.z + player->field_e5c);
    ScaleRows(local, modelScale);
    CMatrix::s_TempMat = transform;
    transform.Multiply(local, CMatrix::s_TempMat);

    aiming = player->pathBits.bit27;
    int hasEmitter = GetBulletEmitterMatrix();
    int prior = hasMuzzleFlash;
    prior |= hasEmitter != 0;
    hasMuzzleFlash = prior;
    CVector3 direction, position;
    player->GetCamera()->GetForward(direction);
    player->GetCamera()->GetPosition(position);
    weapon->position = position;
    weapon->direction = direction;
}

void CPlayerWeaponObject::BeginUpdate(float dt) {
    if (weapon && !g_bInMultiplayerMode) {
        int reserve = weapon->reserveAmmo;
        if (reserve != lastReserve) lastReserve = reserve;
    }
    if (visible) {
        UpdateAnimation(dt);
        if (!player->flags.hideWeapon) {
            UpdateWeaponTransforms();
            weapon->Update(dt, false);
            UpdateMuzzleFlash();
        }
    }
}

void CPlayerWeaponObject::AttemptUpdate(float) {}

void CPlayerWeaponObject::CommitUpdate() {}

void CPlayerWeaponObject::Draw(CDrawContext &context) {
    if (context.viewport->view != player->viewWord) return;
    if (state > 0) { state--; return; }
    if (!poseEvaluated) { DebugMsg("CPlayerWeaponObject::Draw(): animation for 0x%08x has not been updated.\n                             Skipping draw that would result in a frame of still pose.\n\n", this); return; }
    CMatrix *saved = context.modelView;
    context.modelView = &transform;
    DrawCommand command;
    command.parameters[1] = (void *)mesh;
    command.secondKey = 0;
    command.parameters[0] = this;
    command.execute = DrawWeapon;
    command.parameters[2] = (void *)1;
    command.parameters[3] = 0;
    command.sortKey = (unsigned int)this;
    context.AddCommand((ERenderBins)11, command);
    context.modelView = saved;
}

void CPlayerWeaponObject::DrawWeapon(CDrawContext &context, void **parameters) {
    CPlayerWeaponObject *self = (CPlayerWeaponObject *)parameters[0];
    context.ClearZBuffer();
    context.EndDraw();
    float angle;
    if (!(self->player->fov <= 0.0f))
        angle = (self->fovScale * 0.017453294f) * self->player->fov;
    else
        angle = (self->fovScale * 0.017453294f) * DEFAULT_FOV;
    CCamera camera(self->player->camera);
    if (g_NumPlayers == 2) {
        if (g_PauseScreen.paused) {
            camera.SetPerspective(tanf(angle), tanf(angle * CCamera::ASPECT_4x3));
        } else {
            camera.SetPerspective(tanf(angle), tanf(angle * CCamera::ASPECT_4x3) * 0.5f);
        }
    } else {
        camera.SetPerspective(tanf(angle), tanf(angle * CCamera::ASPECT_4x3));
    }
    CDrawContext *weaponContext = g_screen.NewDrawContext(camera, g_viewport);
    weaponContext->BeginDraw(false);

    bool suppressed = self->weapon->crc == 0xafaa5cf9;
    if (self->weapon->GetMuzzleFlashStatus() && !suppressed && !self->player->pathBits.noShells) {
        CStaticObject *flash = self->muzzleFlash;
        if (flash) {
            CMatrix world;
            CopyMatrix(world, self->muzzleMatrix);
            CMatrix *saved = context.modelView;
            context.modelView = &world;
            CStaticMesh *mesh = (CStaticMesh *)flash->model;
            if (mesh) {
                StaticMeshPart **parts = mesh->mesh->parts;
                for (int i = 0; i < 2; ++i) {
                    if (parts[i]) {
                        void *data[4] = {mesh, (void *)3, 0, (void *)i};
                        CStaticMesh::DrawMesh(context, data);
                    }
                }
            }
            context.modelView = saved;
        }
    }
    int draw = 1;
    if (self->player->pathBits.bit27) {
        int mode = g_cheats.unknown_8 ? 3 : self->zoomType;
        if (mode == 3) {
            if (!self->weapon->reloading || !self->weapon->reserveAmmo)
                draw = 0;
        } else if (self->aimOverlay && !self->weapon->reloading) {
            draw = 0;
        }
    }
    if (!g_scene.GetPlayer(0)->hud.letterboxState && draw)
        CAnimObject::DrawMesh(context, parameters);
    weaponContext->EndDraw();
    g_screen.DeleteDrawContext(weaponContext);
    context.BeginDraw(false);
}

bool CPlayerWeaponObject::IsSelectable() const {
    if (weapon->weaponClass == 7) return weapon->loadedAmmo + weapon->reserveAmmo != 0;
    return enabled;
}

void CPlayerWeaponObject::Shoot(EWeaponShootType type, int value) {
    weapon->Shoot(type, (float)value, -1.0f);
}

void CPlayerWeaponObject::DoneReloading() { weapon->DoneReloading(); }

void CPlayerWeaponObject::AddAmo(int count) { weapon->AddAmo(count); }

void CPlayerWeaponObject::SetAmmo(unsigned int loaded, unsigned int reserve) { weapon->SetAmmo(loaded, reserve); }

unsigned int CPlayerWeaponObject::IsDrawEnabled() const { return visible && !player->flags.hideWeapon; }

int CPlayerWeaponObject::GetBulletEmitterMatrix() {
    muzzleJoint = -1;
    muzzleJoint = GetSkeleton()->FindJoint("jo_fire");
    hasMuzzleFlash = 1;
    muzzleFlash = g_pStaticObjectMuzzleFlashPlayer;
    return 1;
}

static inline void ScaleByHalf(CVector3 &drift, const CVector3 &v) {
    drift.Set(v.x * 0.5f, v.y * 0.5f, v.z * 0.5f);
}

static inline void TransformPoint(CVector3 &v, const CMatrix &m) {
    CVector3 out;
    out.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x + m.row[3].x;
    out.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y + m.row[3].y;
    out.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z + m.row[3].z;
    v = out;
}

static inline void RotateVelocity(CVector3 &v, const CMatrix &m) {
    CVector3 out;
    out.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x;
    out.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y;
    out.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z;
    v = out;
}

void CPlayerWeaponObject::CreateEjectedShell(int id) {
    int joint = GetSkeleton()->FindJoint("jo_shell");
    if (joint < 0)
        return;
    CThrownObject *shell = CreateSpecialThrownObject(0, id, -1);
    if (!shell)
        return;

    shell->drawArgument = (int)this;
    CMatrix bind(*(joint + JointMatrices()));
    CVector3 position = bind.GetPos();
    position.x += modelOffset.x;
    position.y += modelOffset.y;
    position.z += modelOffset.z;
    position.y += 1.0f;
    position.x /= modelScale.x;
    position.y /= modelScale.y;
    position.z /= modelScale.z;
    TransformPoint(position, transform);

    float vx, vy, vz, x, y, z;
    switch (id) {
    case 0x57756861:
        vx = MathFunRandomReal(2.3f, 2.5f) * 0.01668335125f;
        vy = MathFunRandomReal(-0.3f, -0.2f) * 0.01668335125f;
        vz = MathFunRandomReal(1.7f, 1.9f) * 0.01668335125f;
        x = MathFunRandomReal(-0.3f, 0.3f);
        y = MathFunRandomReal(-0.3f, 0.3f);
        z = MathFunRandomReal(-0.3f, 0.3f);
        break;
    case 0x1f3ea5cd:
    case 0x357a1c01:
    default:
        vx = MathFunRandomReal(1.2f, 1.5f) * 0.01668335125f;
        vy = MathFunRandomReal(-0.3f, -0.2f) * 0.01668335125f;
        vz = MathFunRandomReal(1.8f, 2.2f) * 0.01668335125f;
        x = MathFunRandomReal(-0.5f, 0.5f);
        y = MathFunRandomReal(-0.5f, 0.5f);
        z = MathFunRandomReal(-0.5f, 0.5f);
        break;
    }
    if (weapon->crc == 0x52df0b5f) {
        vx = MathFunRandomReal(-1.3f, -1.1f) * 0.01668335125f;
        vy = MathFunRandomReal(-1.2f, -0.8f) * 0.01668335125f;
        vz = MathFunRandomReal(2.0f, 2.4f) * 0.01668335125f;
        x = MathFunRandomReal(-0.3f, 0.3f);
        y = MathFunRandomReal(-0.3f, 0.3f);
        z = MathFunRandomReal(-0.3f, 0.3f);
    }
    CVector3 velocity(vx, vy, vz);
    RotateVelocity(velocity, transform);
    shell->SetPosition(position);
    CVector3 drift;
    ScaleByHalf(drift, player->GetWorldLinearVelocity());
    velocity += drift;
    shell->SetCollisionId((EClsnId)-1);
    shell->SetVelocity(velocity);
    CMatrix orientation(transform);
    RotatePitch(orientation, x);
    RotateRoll(orientation, y);
    RotateYaw(orientation, z);
    shell->rollOrientation.SetFromMatrix(orientation);
    shell->BeginUpdate(1.0f);
}

void CPlayerWeaponObject::SetAnimFolder(const char *folder) { strcpy(name, folder); }

void CPlayerWeaponObject::SetWeaponName(const char *value) {
    if (value) strcpy(weaponName, value);
    else weaponName[0] = 0;
}

void SetMuzzleStatusForPlayer(bool, int player) {
    g_scene.GetPlayer(player)->GetCurrentWeapon()->muzzleFlashStatus = 1;
}

void CPlayerWeaponObject::Destroy() { g_AnimObjFactory.ReleaseObject(this); }

int CPlayerWeaponObject::SetAnimationState(const char *name, int value) {
    if (!IsDrawEnabled())
        return 0;
    choreographer.Disable(&m_partitionT11Hopper);
    return CAnimObject::SetAnimationState(name, value);
}

int CPlayerWeaponObject::SetAnimationState(const char *name, EALA::Task *task) {
    if (!IsDrawEnabled())
        return 0;
    choreographer.Disable(&m_partitionT11Hopper);
    return CAnimObject::SetAnimationState(name, task);
}

int CPlayerWeaponObject::SetAnimationState(const char *name, int value, Partition which) {
    if (!IsDrawEnabled())
        return 0;
    EALA::Character::Skeleton::Partition *part = 0;
    switch (which) {
    case PartitionDefault:
        break;
    case PartitionAlternate:
        part = &m_partitionT11Hopper;
        break;
    }
    if (part && !m_partitionT11Hopper.Initialized()) {
        m_partitionT11Hopper.Initialize(&skeleton, 1, true);
        m_partitionT11Hopper += "jo_Hop";
        m_partitionT11Hopper += "jo_Strip1";
        m_partitionT11Hopper += "jo_Strip2";
        m_partitionT11Hopper += "jo_Strip3";
        m_partitionT11Hopper += "jo_Strip4";
        m_partitionT11Hopper += "jo_Strip5";
        m_partitionT11Hopper += "jo_Strip6";
    }
    stateTask.event = value;
    stateTask.owner = this;
    choreographer.SetState(name, &stateTask, 0.25f, part);
    return 0;
}

static inline float ReadFloat(LevelFileContentsStruct_ *level, int i) {
    return *(float *)level->data[i]->values;
}

static inline const char *ReadString(LevelFileContentsStruct_ *level, int i) {
    return *(const char **)level->data[i]->values;
}

void CPlayerWeaponObject::InitProperties(LevelFileContentsStruct_ *level) {
    CVector3 v;
    v.Set(ReadFloat(level, 11), ReadFloat(level, 12), ReadFloat(level, 13));
    modelOffset = v;
    v.Set(ReadFloat(level, 14), ReadFloat(level, 15), ReadFloat(level, 16));
    modelRotation = v;
    v.Set(ReadFloat(level, 17), ReadFloat(level, 18), ReadFloat(level, 19));
    if (v.x == 0.0f)
        v.x = 1.0f;
    if (v.y == 0.0f)
        v.y = 1.0f;
    CVector3 *scaleVector = &v;
    if (scaleVector->z == 0.0f)
        scaleVector->z = 1.0f;
    modelScale = v;
    float amount = ReadFloat(level, 21);
    if (!(amount > 0.0f))
        amount = 1.0f;
    fovScale = amount;
    field_3a4 = level->data[20]->value;
    zoomType = level->data[22]->value;

    unsigned char *storage = (unsigned char *)this + 0x400;
    CSprite *sprite;
    aimOverlay = 0;
    const char *overlay = ReadString(level, 3);
    if (overlay) {
        sprite = (CSprite *)storage;
        sprite = sprite ? ::new (sprite) CSprite(overlay, CSprite::SpriteLoadUnknown1) : sprite;
        aimOverlay = sprite;
        storage += sizeof(CSprite);
    }
    crosshair = 0;
    const char *sight = ReadString(level, 4);
    if (sight) {
        sprite = (CSprite *)storage;
        sprite = sprite ? ::new (sprite) CSprite(sight, CSprite::SpriteLoadUnknown1) : sprite;
        crosshair = sprite;
    }

    float pitch = ReadFloat(level, 24);
    float yaw = ReadFloat(level, 25);
    float scale = ReadFloat(level, 26);
    if (scale == 0.0f)
        scale = 1.0f;
    if (g_bInMultiplayerMode) {
        yaw *= 0.75f;
        pitch *= 0.75f;
        scale *= 0.75f;
    }
    recoilYaw = yaw;
    recoilPitch = pitch;
    recoilRecovery = scale;
    flashScale = ReadFloat(level, 23);
    zoomFov = ReadFloat(level, 27);
    zoomTurnScale = ReadFloat(level, 28);
    flashEffect = level->data[10]->value;
    SetAnimFolder(ReadString(level, 7));
    unsigned int crc = GetStringCRC(ReadString(level, 6));
    const char *label = g_pPopUpMessageHandler->tables[0].GetStringFromCRC(crc);
    if (!label) {
        label = "ZZZ in .cpp! (dwc)";
        printf(" ############### Warning: Weapon >%s< not localized!\n", ReadString(level, 6));
    }
    SetWeaponName(label);
}

// Inline, but defined after the class: player.cpp calls SetDrawDelay.
inline void CPlayerWeaponObject::Init() { CAnimObject::Init(); }
inline void CPlayerWeaponObject::SetDrawDelay(int delay) { state = delay; }
inline CPlayerWeaponObject *CPlayerWeaponObject::AsPlayerWeaponObject() { return this; }
inline const CPlayerWeaponObject *CPlayerWeaponObject::AsPlayerWeaponObject() const { return this; }
