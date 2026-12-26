// AI-assisted reconstruction from GR8E69; see docs/Bullets.md. The base of every bullet: its lifetime, its transform
// and the defaults that projectile and thrown bullets override.
#include "profile.h"
#include <map>
#include "DwiNew.h"
#include "Bullet.h"

CBullet::CBullet() { bulletKind = 0; }

CBullet::~CBullet() {}

void CBullet::Init(bool keep) {
    localToWorld.Ident();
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

void BulletBaseDraw();
void CBullet::Draw(CDrawContext &) { BulletBaseDraw(); }
void BulletBaseDraw() {}
