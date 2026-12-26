// AI-assisted reconstruction from GR8E69; see docs/Bullets.md. The base of every bullet: its lifetime, its transform
// and the defaults that projectile and thrown bullets override.
#include "profile.h"
#include <map>
#include "DwiNew.h"
#include "Bullet.h"

CBullet::CBullet() { bulletKind = 0; }

CBullet::~CBullet() {}

void CBullet::Init(bool keep) {
    localToWorld.GetSlot(0);
    field_b0 = 0.0f;
    collisionId = static_cast<EClsnId>(-1);
    field_b4 = 3.402823466e+38f;
    if (!keep) {
        nextNode = 0;
        previousNode = 0;
    }
}

void CBullet::Shutdown() {
    field_b0 = 0.0f;
    collisionId = static_cast<EClsnId>(-1);
    field_b4 = 3.402823466e+38f;
}

// Stand-ins: between Shutdown and GetPosition .rodata holds 1, 0 | 0, 1 | 0, 1 | 0 | 0, 1 | 0, 1, which no surviving function
// uses. The linker removed the unused functions they belonged to. A function's constants are never repeated, so there were
// at least six; how the values were divided among them, and what the functions did, is unknown.
static float RemovedFunction1(float x) { return x > 1.0f ? x : 0.0f; }
static float RemovedFunction2(float x) { return x > 0.0f ? x : 1.0f; }
static float RemovedFunction3(float x) { return x > 0.0f ? x : 1.0f; }
static float RemovedFunction4() { return 0.0f; }
static float RemovedFunction5(float x) { return x > 0.0f ? x : 1.0f; }
static float RemovedFunction6(float x) { return x > 0.0f ? x : 1.0f; }

void BulletBaseDraw();
void CBullet::Draw(CDrawContext &) { BulletBaseDraw(); }
void BulletBaseDraw() {}

unsigned int CBullet::IsDrawEnabled() const { return 1; }
void CBullet::GetPosition(CVector3 &v) const { v = localToWorld.GetPos(); }
void CBullet::GetRightward(CVector3 &v) const { v = localToWorld.GetRight(); }
void CBullet::GetForward(CVector3 &v) const { v = localToWorld.GetFront(); }
void CBullet::GetUp(CVector3 &v) const { v = localToWorld.GetUp(); }
void CBullet::GetTMLocalToWorld(CMatrix &out) const { out = localToWorld; }
CBullet *CBullet::AsBullet() { return this; }
const CBullet *CBullet::AsBullet() const { return this; }
float CBullet::GetDamage() const { return 0.0f; }
int CBullet::GetScriptBulletType() const { return -1; }
ISceneNode *CBullet::GetFiredBy() const { return 0; }
CThrownBullet *CBullet::AsThrown() { return 0; }
CProjectileBullet *CBullet::AsProjectile() { return 0; }
void CBullet::GetVelocity(CVector3 &) {}
void CBullet::SetExclusionPair(ISceneNode *) {}
void CBullet::Penetrate(const CCollision &) {}
void CBullet::SetDamage(float) {}
void CBullet::SetBlastRadius(float) {}
void CBullet::SetExplosionParticleSystem(unsigned long, EXPLOSION_PARTICLE_TYPE) {}
