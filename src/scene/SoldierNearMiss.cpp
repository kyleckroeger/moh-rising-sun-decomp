// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"
#include "Bullet.h"
#include "ScriptTimers.h"
#include "EnemyTeams.h"

static inline bool IsEnemy(const CSoldierObject *self, const CSoldierObject *other) {
    return AreEnemyTeams(((CAIObject *)self->aiObject)->team, ((CAIObject *)other->aiObject)->team);
}

void CSoldierObject::LineAlmostCollided(CBullet *bullet) const {
    bool friendly = false;
    if (bullet) {
        if (bullet->GetFiredBy() && bullet->GetFiredBy()->AsSoldierObject() &&
            !IsEnemy(this, bullet->GetFiredBy()->AsSoldierObject()))
            friendly = true;
        else if (bullet->GetFiredBy() && bullet->GetFiredBy()->AsPlayerObject() &&
                 !AreEnemyTeams(((CAIObject *)aiObject)->team, 1))
            friendly = true;
    }
    BSRegisterTimerEvent(5, 50, scriptObject, (void *)friendly, TIMER_KEEP_EARLIER);
}
