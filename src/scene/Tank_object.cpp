// AI-assisted reconstruction from GR8E69 Tank_object.cpp, with Medal of Honor: Frontline as a semantic reference. See docs/SceneObjects.md.
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "Sphere.h"
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "VolFrustum.h"
#include "SoldierHands.h"
#include "CRC.h"
#include <string.h>
#include "AIFilterGlobal.h"
#include "AIBehavior.h"
#include "AIDoodad.h"
#include "Weapon.h"
#include "WeaponFactory.h"
#include "Bullet.h"
#include "ParticleClock.h"
#include "StringCRC.h"
#include "Volume.h"
#include "MathFun.h"
#include "SceneObjectDraw.h"

void CTankObject::CommonInit() {
    memset(weaponSlots, -1, sizeof(weaponSlots));
    memset(weapons, 0, sizeof(weapons));
    lookObject = 0;
    pathNodeTimer = 0;
    flags.allowCollisionDamage = 1;
}

CTankObject::CTankObject() {
    CommonInit();
}

void CTankObject::InitAI() {
    CAITankDoodad *doodad = &aiDoodad;
    doodad->Init(this);
    CAITankObject *ai = (CAITankObject *)doodad->CAITankDoodad::GetAIObject();
    aiObject = ai;
    ai->tankNode = this;
}

CAIObject *CTankObject::GetAIObject() { return (CAIObject *)aiObject; }

void CTankObject::CleanUp() {
    g_aigAIFilterGlobalObject.EnableAllAStarPathNodes();
    aiDoodad.CleanUp();
    for (int i = 0; i < 3; i++) {
        if (weapons[i])
            g_WeaponFactory.DestroyWeapon(weapons[i]);
    }
    CHierObject::CleanUp();
}

void CTankObject::BeginUpdate(float dt) {
    CHierObject::BeginUpdate(dt);
    for (int i = 0; i < 3; i++) {
        if (weapons[i])
            weapons[i]->Update(dt, 0);
    }
    aiObject->PreUpdate();
}

void CTankObject::UpdateAI(float dt) {
    aiObject->Update(dt);
    if (pathNodeTimer <= 0) {
        g_aigAIFilterGlobalObject.EnableAllAStarPathNodes();
        g_aigAIFilterGlobalObject.DisableCollidingAStarPathNodes(GetWorldBoundingVolume(ISceneNode::EVolumeType(0)));
        pathNodeTimer = 60;
    } else {
        pathNodeTimer -= (int)dt;
    }
}

void CTankObject::AttemptUpdate(float dt) { CHierObject::AttemptUpdate(dt); }
void CTankObject::CommitUpdate() { CHierObject::CommitUpdate(); }

long long MathFunGetRandomPercent();
int MathFunTestPercent(long long, long long);

void CTankObject::HandleBulletCollision(CBullet *bullet, const CCollision &collision) {
    if (bullet->AsProjectile()) {
        CMatrix matrix;
        CMatrix *saved = &matrix;
        const SClsnContact *contact = collision.contacts;
        saved->Ident();
        saved->SetPos(contact->position);
        if (MathFunTestPercent(MathFunGetRandomPercent(), 30)) {
            IMovingSceneNode *hit = (IMovingSceneNode *)CPSManager::Create(GetStringCRC("bullethit"), 1, eParticleSystemDefault);
            if (hit)
                hit->SetTMLocalToWorld(*saved);
        }
        for (int i = 0; i < 2; i++) {
            IMovingSceneNode *spark;
            if (MathFunTestPercent(MathFunGetRandomPercent(), 65))
                spark = (IMovingSceneNode *)CPSManager::Create(GetStringCRC("Bullet_Sparks_One"), 1, eParticleSystemDefault);
            else
                spark = (IMovingSceneNode *)CPSManager::Create(GetStringCRC("Bullet_Sparks_Two"), 1, eParticleSystemDefault);
            if (spark)
                spark->SetTMLocalToWorld(matrix);
        }
    }
    CStaticObject::HandleBulletCollision(bullet, collision);
}

static inline void RotateFlash(CMatrix &local, const CVector3 &axis, float angle) {
    CMatrix storage;
    CMatrix &rotation = storage;
    CVector3 origin = local.GetPos();
    local.SetPos(CVector3(0.0f, 0.0f, 0.0f));
    rotation.BuildRot(axis, angle);
    CMatrix::s_TempMat = local;
    local.Multiply(rotation, CMatrix::s_TempMat);
    local.SetPos(origin);
}

static inline void ScaleRows(CMatrix &m, float scale) {
    m.row[0].x *= scale;
    m.row[0].y *= scale;
    m.row[0].z *= scale;
    m.row[1].x *= scale;
    m.row[1].y *= scale;
    m.row[1].z *= scale;
    m.row[2].x *= scale;
    m.row[2].y *= scale;
    m.row[2].z *= scale;
    m.row[3].x *= scale;
    m.row[3].y *= scale;
    m.row[3].z *= scale;
}

static inline CVector3 UpAxis() { return CVector3(0.0f, 1.0f, 0.0f); }

static inline void ResetMatrix(CMatrix &m) { m.Ident(); }

void CTankObject::Draw(CDrawContext &context) {
    CHierObject::Draw(context);
    for (int i = 0; i < 8; ++i) {
        int slot = weaponSlots[i];
        if (slot < 0 || slot >= 3 || !weapons[slot])
            continue;
        IMovingSceneNode *flash = (IMovingSceneNode *)weapons[slot]->muzzleFlash;
        if (!flash || !weapons[slot]->GetMuzzleFlashStatus() || ((int)weapons[slot]->field_354 & 3))
            continue;
        CMatrix storage;
        CMatrix &world = storage;
        world.Ident();
        CMatrix attach;
        ResetMatrix(attach);
        float angle = MathFunRandomReal(0.0f, 6.28f);
        CHierObject *sub = (CHierObject *)GetSubObject(i);
        if (!sub)
            continue;
        world = sub->transform;
        sub->GetAttachPointMatrix(0xe6e804d5, attach);
        PreMultiply(world, attach);
        {
            const CVector3 &axis = UpAxis();
            RotateFlash(world, axis, -angle);
        }
        if (weapons[slot]->crc == 0x2b31aa85) {
            CMatrix scale;
            scale.Ident();
            ScaleRows(scale, 3.0f);
            PreMultiply(world, scale);
        }
        flash->SetTMLocalToWorld(storage);
        flash->Draw(context);
    }
}

void CTankObject::GetLookMatrix(CMatrix &out) {
    if (lookObject) {
        out = GetSubObject(lookObject)->transform;
    } else {
        CVector3 position;
        CVector3 *saved = &position;
        out = transform;
        position = out.GetPos();
        saved->z += 1.0f;
        out.SetPos(position);
    }
}

int CTankObject::AddWeapon(int slot, int crc) {
    if (crc == (int)0xfb9630c9) {
        weapons[slot] = 0;
        return 0;
    }
    CWeapon *weapon = g_WeaponFactory.CreateWeaponByCRC(crc, this, 999);
    weapons[slot] = weapon;
    if (weapon) {
        if (weapon->properties->projectile)
            weapon->bulletClass = 4;
        else
            weapon->bulletClass = 10;
        return 1;
    }
    return 0;
}

void CTankObject::MapWeaponSlot(int weapon, int slot) { weaponSlots[weapon] = slot; }

static inline void AimWeapon(CWeapon *w, const CVector3 &d) { w->direction = d; }
static inline void PlaceWeapon(CWeapon *w, const CVector3 &p) { w->position = p; }

void CTankObject::FireSubObject(int subObject) {
    CMatrix transform;
    CMatrix *matrix = &transform;
    CMatrix attach;
    int slot = weaponSlots[subObject];
    if (slot >= 0 && slot < 3) {
        CHierObject *sub = (CHierObject *)GetSubObject(subObject);
        weapons[slot]->muzzleFlashStatus = 1;
        *matrix = sub->transform;
        sub->GetAttachPointMatrix(0xe6e804d5, attach);
        PreMultiply(*matrix, attach);
        AimWeapon(weapons[slot], transform.GetFront());
        PlaceWeapon(weapons[slot], transform.GetPos());
        weapons[slot]->Shoot((EWeaponShootType)3, 1.0f, -1.0f);
    }
}

CAIDoodad *CTankObject::GetAIDoodad() { return &aiDoodad; }
const CAIDoodad *CTankObject::GetAIDoodad() const { return &aiDoodad; }
CTankObject *CTankObject::AsHierTankObject() { return this; }
