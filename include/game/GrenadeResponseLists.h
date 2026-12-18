// AI-assisted GR8E69 list views. See docs/Behaviors.md.
#ifndef GAME_GRENADE_RESPONSE_LISTS_H
#define GAME_GRENADE_RESPONSE_LISTS_H
#include "AIBehavior.h"
#include "DwiList.h"
#include "Bullet.h"

static inline void SetGrenadeHandled(CThrownBullet *bullet, bool handled) {
    bullet->beingHandled = handled;
}

struct GrenadeResponseArgs {
    BSObject *object;
    CThrownBullet *grenade;
    int nearby;
};

struct ActiveGrenade {
    int field00;
    CThrownBullet *grenade;
    CSoldierObject *soldier;
    int event;
    GrenadeResponseArgs args; // Filled only after UpdateGrenade selects a soldier.
    ActiveGrenade() : field00(0), grenade(0), soldier(0), event(-1) {}
};
typedef dwi::list<ActiveGrenade> ActiveGrenades;
typedef dwi::list<CGrenadeResponseBehavior *> RespondingAIs;
extern ActiveGrenades g_ActiveGrenades;
extern RespondingAIs g_RespondingAIs;
void RemoveActiveResponse(CGrenadeResponseBehavior *);

typedef char ActiveGrenadeSize[sizeof(ActiveGrenade) == 28 ? 1 : -1];
#endif
