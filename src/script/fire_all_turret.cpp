// AI-assisted reconstruction from GR8E69. See docs/research/script-firing.md.
#include "ScriptMuzzle.h"
#include "CameraShake.h"


extern "C" float acosf(float);

static inline void Normalize(CVector3 &v, float length) {
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline void Difference(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

void BIFunc_FireAllTurret01s(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int index = *(*stack - (count - 1));
    char *name = (char *)*(*stack - (count - 2));
    BSObject *source = (BSObject *)*(*stack - (count - 3));
    int aim = *(*stack - (count - 5));
    BSObject *target = (BSObject *)*(*stack - (count - 6));
    int chance = *(*stack - (count - 7));
    int unrestricted = *(*stack - (count - 8));

    float scale = 512.0f;
    CVector3 position;
    CVector3 destination;
    int bullet = 0;
    float speed = 5.0f;
    bool projectile = true;
    float spread = 0.0f;
    int crc = AssetCRC(name);
    int weaponIndex = 0;
    WeaponProperties *props = g_pWeaponFactory->GetWeaponPropertiesByCRC(crc, &weaponIndex);
    if (props) {
        bullet = props->bulletIndex;
        speed = props->bulletSpeedScale;
        if (!props->projectile)
            projectile = false;
        spread = props->turretSpread;
    }
    AttachMesh *mesh = *GunMesh(source, index);
    int n = mesh->nodeCount;
    AttachMesh::Node *node = mesh->nodes;
    CMatrix world;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    int roll = MathFunGetRandomPercent();
    bool fire = false;
    if (g_bFakeBulletsEnabled && roll > chance)
        return;

    for (int i = 0; i < n; ++i, ++node) {
        if (node->id != 0x1e7e33c8)
            continue;
        GunTransform(world, source, index, *node);
        position = world.GetPos();
        CVector3 direction;
        if (!aim) {
            direction = world.GetFront();
            fire = true;
        } else {
            if (target && target->gameObject && target->gameObject->GetSceneNode()) {
                ISceneNode *sceneNode = target->gameObject->GetSceneNode();
                sceneNode->GetPosition(destination);
                if (sceneNode->AsMovingNode()) {
                    CPlayerObject *player = target->gameObject->GetSceneNode()->AsPlayerObject();
                    CHierObject *gun;
                    if (player && (player->pathFlags & 0x8000) && (gun = player->mmgHierarchy) != 0) {
                        Difference(direction, position, destination);
                        float time = sqrtf(direction.LengthSquared()) / speed;
                        CVector3 velocity = ((ISceneNode *)gun)->GetWorldLinearVelocity();
                        velocity *= time;
                        destination += velocity;
                    }
                }
            }
            Difference(direction, destination, position);
            if (unrestricted) {
                fire = true;
            } else {
                CVector3 flat(direction);
                flat.z = 0.0f;
                Normalize(flat, sqrtf(flat.LengthSquaredXY()));
                Normalize(direction, sqrtf(direction.LengthSquared()));
                CVector3 front(world.GetFront());
                front.z = 0.0f;
                Normalize(front, sqrtf(front.LengthSquaredXY()));
                float angle = acosf(front.x * flat.x + front.y * flat.y + front.z * flat.z) * 57.295776f;
                if (!(angle <= -90.0f) && !(angle >= 90.0f))
                    fire = true;
            }
        }
        if (fire) {
            AdjustAim(direction, spread);
            CBullet *shot = g_pBulletFactory->CreateBullet(bullet, projectile, position, direction, speed,
                                                          (EClsnId)4, scale, source->gameObject->GetSceneNode());
            if (shot)
                g_scene.ExcludeCollision(*source->gameObject->GetSceneNode(), *shot, -1);
            if (g_camera.IsPointVisible(position, *g_pDrawContext))
                ShowGunFlash(world);
        }
        fire = false;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
