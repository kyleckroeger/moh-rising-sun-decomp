// AI-assisted reconstruction from GR8E69; see docs/Bullets.md.
#include "Bullet.h"
#include "BulletFactory.h"
void CThrownBullet::Destroy() { g_pBulletFactory->DestroyBullet(this); }
