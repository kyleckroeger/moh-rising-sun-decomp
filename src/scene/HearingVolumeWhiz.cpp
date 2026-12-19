// Codex-assisted adaptation from Frontline src/game/hearingvolume.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#include "Bullet.h"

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
