// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptBuiltins.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "TriggerObject.h"
#include "ScriptProjectile.h"
#include "Bullet.h"
#include "AITargeting.h"

extern "C" float sqrtf(float);
extern "C" float cosf(float);
extern "C" float sinf(float);
extern "C" double tan(double);

void BIFunc_FireProjectile(int **stack, void *owner) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    char *name = (char *)*(*stack - (count - 1));
    float spread = *(float *)(*stack - (count - 2));
    int overrideDamage = *(*stack - (count - 3));
    float damage = *(float *)(*stack - (count - 4));
    float radius = *(float *)(*stack - (count - 5));
    BSObject *source = (BSObject *)*(*stack - (count - 6));
    BSObject *target = (BSObject *)*(*stack - (count - 7));
    int attachment = *(*stack - (count - 8));
    float angle = *(float *)(*stack - (count - 9));
    int overrideEffects = *(*stack - (count - 10));
    char *effect0 = (char *)*(*stack - (count - 11));
    char *effect1 = (char *)*(*stack - (count - 12));
    char *effect2 = (char *)*(*stack - (count - 13));
    char *effect3 = (char *)*(*stack - (count - 14));
    float scale = 512.0f;
    CVector3 position;
    CVector3 direction;
    int bullet = 0;
    float speed = 5.0f;
    bool projectile = true;
    ReadWeapon(name, bullet, speed, projectile);
    EClsnId id = (EClsnId)18;
    if (projectile)
        id = (EClsnId)4;
    if (source && source->gameObject && source->gameObject->GetSceneNode()) {
        if (attachment) {
            CStaticObject *object = source->gameObject->GetSceneNode()->AsStaticObject();
            AttachMesh *mesh = *(AttachMesh **)object->model;
            AttachMesh::Node *node = FindAttachment(mesh, attachment);
            CMatrix matrix;
            if (!CMatrix::s_ClassInit)
                CMatrix::InitClass();
            source->gameObject->GetSceneNode()->GetTMLocalToWorld(matrix);
            CMatrix::s_TempMat = matrix;
            matrix.Multiply(node->matrix, CMatrix::s_TempMat);
            position = matrix.GetPos();
        } else {
            source->gameObject->GetSceneNode()->GetPosition(position);
        }
    } else if (source && source->nativeObject) {
        source->nativeObject->GetPosition(position);
    }
    CVector3 velocity(0.0f, 0.0f, 0.0f);
    if (target && target->gameObject && target->gameObject->GetSceneNode()) {
        ISceneNode *node = target->gameObject->GetSceneNode();
        node->GetPosition(direction);
        if (node->GetAIDoodad() && node->GetAIDoodad()->filter) {
            velocity = CVector3(node->GetAIDoodad()->filter->object->Physics()->displacement);
        } else if (node->AsMovingNode()) {
            velocity = node->AsMovingNode()->GetWorldLinearVelocity();
        }
    } else if (target && target->nativeObject) {
        target->nativeObject->GetPosition(direction);
    }
    direction -= position;
    float time = sqrtf(direction.LengthSquared()) / speed;
    velocity *= time;
    direction += velocity;
    bool fire = true;
    if (!(angle < 0.0f)) {
        // These cache the first accepted angle. The tangent below uses the current one.
        static float cosAngle = cosf(angle * 0.017453294f);
        static float sinAngle = sinf(angle * 0.017453294f);
        CVector3 flat(direction.x, direction.y, 0.0f);
        float height = direction.z;
        float distance = sqrtf(flat.LengthSquared());
        if (!(height <= distance * (cosAngle / sinAngle))) {
            fire = false;
        } else {
            float speedXY = sqrtf(distance * distance * 0.0013638377f /
                                  ((sinAngle / cosAngle) * distance - height));
            scale = (speedXY / cosAngle - 0.1f) * 568.888916f;
            direction.z = 0.0f;
            float xy = sqrtf(direction.LengthSquaredXY());
            direction.z = xy * (float)tan(angle * 0.017453294f);
        }
    }
    if (fire) {
        AdjustAim(direction, spread);
        CBullet *shot = g_pBulletFactory->CreateBullet(bullet, projectile, position, direction, speed,
                                                      id, scale, (ISceneNode *)owner);
        if (shot) {
            if (overrideDamage) {
                shot->SetDamage(damage);
                shot->SetBlastRadius(radius);
            }
            if (overrideEffects) {
                shot->SetExplosionParticleSystem(AssetCRC(effect0), (CBullet::EXPLOSION_PARTICLE_TYPE)0);
                shot->SetExplosionParticleSystem(AssetCRC(effect1), (CBullet::EXPLOSION_PARTICLE_TYPE)1);
                shot->SetExplosionParticleSystem(AssetCRC(effect2), (CBullet::EXPLOSION_PARTICLE_TYPE)2);
                shot->SetExplosionParticleSystem(AssetCRC(effect3), (CBullet::EXPLOSION_PARTICLE_TYPE)3);
            }
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
