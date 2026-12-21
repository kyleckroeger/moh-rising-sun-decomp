// AI-assisted reconstruction from GR8E69. See docs/Bullets.md.
#include "Bullet.h"
#include "SceneObjects.h"
#include "StaticMesh.h"
#include "PlayerMatrixInit.h"
#include "MatrixProduct.h"
#include "Fiber.h"
#include "IDestructible.h"
extern "C" float sqrtf(float);
extern int g_bInMultiplayerMode;
extern CStaticObject *g_pStaticObjectGrenade, *g_pStaticObjectBazooka, *g_pStaticObjectStickGrenade;
extern CStaticObject *g_pStaticObjectKnife, *g_pStaticObjectWrench;
void DebugMsg(const char *, ...);

struct DrawBinding {
    unsigned char unknown_0[0x18];
    int owner;
};
static inline int ViewOwner(CDrawContext &context) {
    return (*(DrawBinding **)context.unknown114)->owner;
}

static const char warning[] __attribute__((section(".rodata.warning"), aligned(4))) =
    "WARNING: Unknown thrown bullet type in Draw.  Type %d\n";

static inline void RotateY(CMatrix &m, float angle) {
    RotatePlayerView(m, CVector3(0.0f, 1.0f, 0.0f), -angle);
}
static inline void RotateZ(CMatrix &m, float angle) {
    RotatePlayerView(m, CVector3(0.0f, 0.0f, 1.0f), -angle);
}

void CThrownBullet::Draw(CDrawContext &context) {
    if (g_bInMultiplayerMode && owner && owner->AsPlayerObject() &&
        ViewOwner(context) != owner->AsPlayerObject()->viewWord &&
        field_b0 > properties->fuseFrames - 2.0f)
        return;
    CStaticObject *object = 0;
    switch (type) {
    case 1:
    case 5:
        object = g_pStaticObjectGrenade;
        break;
    case 2:
        object = g_pStaticObjectStickGrenade;
        break;
    case 4:
        object = g_pStaticObjectKnife;
        break;
    case 7:
        object = g_pStaticObjectWrench;
        break;
    case 0:
    case 6:
    case 8:
    case 9:
    case 10:
    case 11:
        object = g_pStaticObjectBazooka;
        break;
    default:
        DebugMsg(warning, type);
        break;
    }
    if (object) {
        CMatrix worldStorage;
        CMatrix &world = InitMatrix(worldStorage);
        CMatrix rotation;
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
        rotation.BuildRotX(field_170.x);
        RotateY(rotation, field_170.y);
        RotateZ(rotation, field_170.z);
        MultiplyRows(world.row, rotation, localToWorld);
        CStaticMesh *mesh = (CStaticMesh *)object->model;
        if (mesh) {
            context.modelView = &world;
            mesh->Draw(context, 0, 3, (ERenderBins)4, (ERenderBins)9);
        }
    }
}

int CThrownBullet::IsVisible(CDrawContext &context) const { return ((const CVolFiber *)worldVolume)->CVolFiber::TestVisibility(context); }

int CThrownBullet::GetScriptBulletType() const {
    switch (type) {
    case 0:
    case 6:
    case 8:
    case 9:
    case 10:
    case 11:
        return 21;
    case 2:
    case 4:
    case 7:
        return 24;
    default:
        DebugMsg("WARNING: Unknown thrown bullet type in GetScriptBulletType.  Type %d\n", type);
    case 1:
    case 5:
        return 3;
    }
}

void CThrownBullet::Explode() { explodeNow = caught ^ 1; }
void CThrownBullet::SetDetonationTime(float time) {
    if (properties->IsTimed()) field_b0 = time;
}
void CThrownBullet::HandleBulletCollision(CBullet *bullet, const CCollision &) {
    if (bullet->AsProjectile()) Explode();
}
void CThrownBullet::Halt() {
    velocity.Zero();
    spin.Zero();
}
void CThrownBullet::ApplyForceTo(const CVector3 &direction, float amount) {
    float scale = amount * 0.001953125f;
    velocity = direction;
    float length = sqrtf(velocity.LengthSquared());
    if (length != 0.0f) velocity *= 1.0f / length;
    velocity *= properties->weight * scale;
    spin = velocity;
}
void CThrownBullet::SomebodyCaughtYou() {
    if (explodeNow) return;
    if (noCatch) return;
    explodeNow = 0;
    caught = 1;
    ((IDestructible *)this)->MarkForDestruction(0);
}
void CThrownBullet::EnterLightVolume(BPDLightVolume *volume) { lightVolumes.AddVolume(volume); }
void CThrownBullet::ExitLightVolume(BPDLightVolume *volume) { lightVolumes.RemoveVolume(volume); }
BPDLightVolume *CThrownBullet::GetLightVolume() { return lightVolumes.GetVolume(); }
