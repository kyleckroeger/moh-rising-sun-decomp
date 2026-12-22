// AI-assisted reconstruction from GR8E69. See docs/research/script-firing.md.
#include "ScriptMuzzle.h"
#include "SoundEventInit.h"


extern float g_numTicks;
unsigned short GetAzimuth(const CVector3 &, const CPlayerObject *);

inline GunshotSoundEvent::GunshotSoundEvent()
    : field_3c(1), field_40(0), field_44(0), field_48(0), field_4c(0) {}

void BIFunc_FireAllGuns(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int index = *(*stack - (count - 1));
    char *name = (char *)*(*stack - (count - 2));
    BSObject *source = (BSObject *)*(*stack - (count - 3));
    int sound = *(*stack - (count - 4));
    int chance = *(*stack - (count - 5));

    float scale = 512.0f;
    CVector3 position;
    CVector3 direction;
    int bullet = 0;
    float speed = 5.0f;
    bool projectile = true;
    CBullet *lastShot = 0;
    int crc = AssetCRC(name);
    int weaponIndex = 0;
    WeaponProperties *props = g_pWeaponFactory->GetWeaponPropertiesByCRC(crc, &weaponIndex);
    if (props) {
        bullet = props->bulletIndex;
        speed = props->bulletSpeedScale;
        if (!props->projectile)
            projectile = false;
    }
    AttachMesh **meshRef = GunMesh(source, index);
    CStaticObject *base = source->gameObject->GetSceneNode()->AsStaticObject();
    if (base) {
        CVector3 velocity = ((ISceneNode *)base)->GetWorldLinearVelocity();
        speed += sqrtf(velocity.LengthSquared());
        // GR8E69 adds to the still-unset coordinates. Each shot replaces
        // them with the transformed origin before passing them on.
        CVector3 offset(velocity);
        offset *= g_numTicks;
        position += offset;
    }
    AttachMesh *mesh = *meshRef;
    int n = mesh->nodeCount;
    AttachMesh::Node *node = mesh->nodes;
    CMatrix world;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    int roll = MathFunGetRandomPercent();
    if (g_bFakeBulletsEnabled && roll > chance)
        return;

    for (int i = 0; i < n; ++i, ++node) {
        if (node->id != (int)0xe6e804d5)
            continue;
        GunTransform(world, source, index, *node);
        position = world.GetPos();
        direction = world.GetFront();
        CVector3 right = world.GetRight();
        CVector3 up;
        up = world.GetUp();
        CBullet *shot = g_pBulletFactory->CreateBullet(bullet, projectile, position, direction, speed,
                                                      (EClsnId)4, scale, source->gameObject->GetSceneNode());
        if (shot) {
            g_scene.ExcludeCollision(*source->gameObject->GetSceneNode(), *shot, -1);
            lastShot = shot;
        }
        if (g_camera.IsPointVisible(position, *g_pDrawContext))
            ShowGunFlash(world);
    }

    if (sound) {
        GunshotSoundEvent shot;
        GunshotSoundEvent &event = shot;
        CVector3 point;
        CPlayerObject *player = g_scene.GetPlayer(0);
        if (base) {
            ((ISceneNode *)base)->GetPosition(point);
            shot.field_24 = GetAzimuth(point, player);
            event.field_38 = 0;
        } else {
            event.field_24 = 0;
            event.field_38 = 1;
        }
        CVector3 listener;
        ((ISceneNode *)player)->GetPosition(listener);
        point -= listener;
        shot.field_28 = sqrtf(point.LengthSquared());
        if (lastShot)
            lastShot->GetPosition(point);
        shot.field_40 = GetAzimuth(point, player);
        point -= listener;
        shot.field_44 = (int)sqrtf(point.LengthSquared());
        shot.field_3c = props->soundType;
        event.field_48 = 0;
        event.field_4c = 0;
        shot.SendEvent();
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
