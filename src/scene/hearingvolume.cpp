// AI-assisted reconstruction from GR8E69 hearingvolume.cpp, with Medal of Honor: Frontline as a semantic reference. See docs/SceneObjects.md.
#include "profile.h"
#include "DwiContainers.h"
#include "Sphere.h"
#include <map>
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "VolFrustum.h"
#include "SoldierHands.h"
#include "CRC.h"
#include "HearingVolume.h"
#include "Bullet.h"
#include "GameSettings.h"
#include "ParticleClock.h"
#include "StringCRC.h"
#include "BulletReflection.h"

CHearingVolume::CHearingVolume() {
    owner = 0;
}

CHearingVolume::~CHearingVolume() {}

void CHearingVolume::Init(IMovingSceneNode *node, EClsnId id, float radius, float height, BulletCallback bulletCallback) {
    transform.Ident();
    CVector3 center(0.0f, 0.0f, height);
    localVolume.center = center;
    localVolume.radius = radius;
    owner = node;
    collisionId = id;
    callback = bulletCallback;
    nextNode = 0;
    previousNode = 0;
    g_scene.Add(*this, 0);
}

void CHearingVolume::GetTMLocalToWorld(CMatrix &out) const { out = transform; }

void CHearingVolume::GetPosition(CVector3 &out) const { out = transform.GetPos(); }

void CHearingVolume::GetRightward(CVector3 &out) const { out = transform.GetRight(); }

void CHearingVolume::GetForward(CVector3 &out) const { out = transform.GetFront(); }

void CHearingVolume::GetUpward(CVector3 &out) const { out = transform.GetUp(); }

IVolume *CHearingVolume::GetLocalBoundingVolume(ISceneNode::EVolumeType) const { return (IVolume *)&localVolume; }

IVolume *CHearingVolume::GetWorldBoundingVolume(ISceneNode::EVolumeType) const { return (IVolume *)&worldVolume; }

void CHearingVolume::BeginUpdate(float) {
    if (owner) {
        owner->GetTMLocalToWorld(transform);
        previousPosition = transform.GetPos();
    }
}

void CHearingVolume::AttemptUpdate(float dt) {
    if (owner) {
        CVector3 move;
        CVector3 &scaled = move;
        CVector3 velocity = owner->GetWorldLinearVelocity();
        move.x = velocity.x * dt;
        scaled.y = velocity.y * dt;
        scaled.z = velocity.z * dt;
        transform.SetPos(previousPosition);
        transform.Translate(move);
    }
    worldVolume.TransformedCopy(localVolume, transform);
    CVector3 minimum, maximum;
    worldVolume.GetExtents(minimum, maximum);
    extentMinX->value = minimum.x;
    extentMinY->value = minimum.y;
    extentMaxX->value = maximum.x;
    extentMaxY->value = maximum.y;
}

void CHearingVolume::CommitUpdate() { previousPosition = transform.GetPos(); }

void CHearingVolume::HandleBulletCollision(CBullet *bullet, const CCollision &collision) {
    if (!g_cheats.unknown_14) {
        if (bullet->AsProjectile()) {
            callback(owner, bullet);
            bullet->SetExclusionPair(this);
            bullet->Penetrate(collision);
            g_scene.ExcludeCollision(*(ISceneNode *)collision.first, *(ISceneNode *)collision.second, -1);
        }
        return;
    }
    const SClsnContact *contact = collision.contacts;
    IMovingSceneNode *spark = (IMovingSceneNode *)CPSManager::Create(GetStringCRC("Pls_impactSpark01"), true, (eParticleSystem)0);
    if (spark) {
        static CVector3 vRight(1.0f, 0.0f, 0.0f);
        CMatrix effect;
        CMatrix &initial = effect;
        initial.Ident();
        CVector3 right, front, direction, reflected;
        bullet->GetForward(direction);
        float dot = Dot(contact->normal, direction);
        float scale = dot * -2.0f;
        reflected.x = contact->normal.x * scale;
        reflected.y = contact->normal.y * scale;
        reflected.z = contact->normal.z * scale;
        reflected += direction;
        Normalize(reflected);
        if (!(__builtin_fabsf(Dot(reflected, vRight)) > 0.99999f)) {
            SetCross(front, reflected, vRight);
            Normalize(front);
            SetCross(right, front, reflected);
        } else {
            CVector3 zAxis(0.0f, 0.0f, 1.0f);
            SetCross(right, reflected, zAxis);
            Normalize(right);
            SetCross(front, reflected, right);
        }
        effect.SetRight(right);
        effect.SetFront(front);
        effect.SetUp(reflected);
        effect.SetPos(contact->position);
        effect.Orthonormalize();
        spark->SetTMLocalToWorld(effect);
    }
    callback(owner, bullet);
}

extern int g_bInMultiplayerMode;
extern int g_bCoopMultiplayer;
void PlayBulletWhiz(const CVector3 &, const CVector3 &, CPlayerObject *);

void PlayBulletWhizBys(IMovingSceneNode *, CBullet *bullet) {
    CVector3 position;
    bullet->GetPosition(position);
    CVector3 direction;
    bullet->GetForward(direction);
    CPlayerObject *listener;
    if (g_bInMultiplayerMode || g_bCoopMultiplayer)
        listener = g_scene.FindClosestPlayer(position);
    else
        listener = g_scene.GetPlayer(0);
    PlayBulletWhiz(position, direction, listener);
}

EClsnId CHearingVolume::GetCollisionId() const { return collisionId; }

void CHearingVolume::SetCollisionId(EClsnId id) { collisionId = id; }
