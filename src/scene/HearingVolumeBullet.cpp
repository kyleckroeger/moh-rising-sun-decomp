// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "HearingVolume.h"
#include "Bullet.h"
#include "GameSettings.h"
#include "ParticleClock.h"
#include "StringCRC.h"
#include "BulletReflection.h"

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
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
        initial.GetSlot(0);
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
