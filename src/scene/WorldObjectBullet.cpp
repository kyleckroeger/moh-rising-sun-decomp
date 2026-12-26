// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "WorldObject.h"
#include "Compartment.h"
#include "Bullet.h"
#include "DecalManager.h"
#include "ParticleClock.h"
#include "BulletReflection.h"

void PlayBackgroundImpactSound(CBullet *, int);
void MakeNoise(void *, CAIObject *, const CVector3 &, int, float, bool, int);

static inline float ImpactDot(const CVector3 &a, const CVector3 &b) {
    float d = a.x * b.x + a.y * b.y;
    d += a.z * b.z;
    return d;
}

static inline void InitMatrix(CMatrix &m) {
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    m.GetSlot(0);
}

void CWorldObject::HandleBulletCollision(CBullet *bullet, const CCollision &collision) {
    const float threshold = 0.0001f;
    const SClsnContact *contact = collision.contacts;
    int hit = 1;
    const CDBTri *triangle = (const CDBTri *)contact->feature;
    if (triangle->flags != -1) {
        for (CompartmentIterator it = BeginCompartments(); it != EndCompartments(); ++it) {
            CCompartment *part = *it;
            if (contact->subVolume == (int)part->GetLocalBoundingVolume((ISceneNode::EVolumeType)5)) {
                hit = part->DoTextureSwap(triangle->flags);
                break;
            }
        }
    }
    if (hit) {
        CMatrix effect;
        InitMatrix(effect);
        CVector3 right, front, axis(1.0f, 0.0f, 0.0f), direction, reflected;
        bullet->GetForward(direction);
        float dot = Dot(contact->normal, direction);
        float scale = dot * -2.0f;
        reflected.x = contact->normal.x * scale;
        reflected.y = contact->normal.y * scale;
        reflected.z = contact->normal.z * scale;
        reflected += direction;
        Normalize(reflected);
        bool back = true;
        if (!(dot > threshold))
            back = false;
        float alignment = __builtin_fabsf(ImpactDot(reflected, axis));
        if (!(alignment > 0.9999f)) {
            SetCross(front, reflected, axis);
            Normalize(front);
            SetCross(right, front, reflected);
        } else {
            CVector3 zAxis(0.0f, 0.0f, 1.0f);
            SetCross(right, reflected, zAxis);
            Normalize(right);
            SetCross(front, reflected, right);
        }
        CMatrix &result = effect;
        result.SetRight(right);
        result.SetFront(front);
        result.SetUp(reflected);
        result.SetPos(contact->position);
        bool alternate = triangle->flags >= 0;
        int projectile = bullet->AsProjectile() != 0;
        bool through = CSurfaceType::IsShootThru(triangle->surface, alternate);
        if (projectile || through) {
            unsigned int crc = CSurfaceType::GetParticleCRC(triangle->surface, alternate);
            if (crc) {
                IMovingSceneNode *system = (IMovingSceneNode *)CPSManager::Create(crc, true, (eParticleSystem)0);
                if (system)
                    system->SetTMLocalToWorld(result);
            }
        }
        if (projectile)
            CDecalManager::AddBulletDecal(collision, back);
        int sound = CSurfaceType::GetSoundIndex(triangle->surface, alternate);
        if (sound) {
            PlayBackgroundImpactSound(bullet, sound);
            MakeNoise(0, bullet->GetFiredBy() ? bullet->GetFiredBy()->GetAIObject() : 0, contact->position, 4, 0.6f, false, 2);
        }
        if (through)
            bullet->Penetrate(collision);
    } else {
        bullet->Penetrate(collision);
    }
}
