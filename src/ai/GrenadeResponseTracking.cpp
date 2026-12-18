// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "GrenadeResponseLists.h"
#include "ScriptTimers.h"

void CGrenadeResponseBehavior::FinishedResponse(CThrownBullet *bullet) {
    if (bullet) {
        ActiveGrenades::iterator it;
        for (it = g_ActiveGrenades.begin(); it != g_ActiveGrenades.end(); ++it) {
            if ((*it).grenade == bullet && (*it).soldier == soldier) {
                (*it).soldier = 0;
                (*it).event = -1;
                SetGrenadeHandled((*it).grenade, false);
            }
        }
    }
    finished = 1;
    heuristicScore = 0.0f;
    grenade = 0;
    caught = 0;
    BSObjectTriggerEvent(aiObject->scriptObject, 268, 0, 0, true);
}

void CGrenadeResponseBehavior::GrenadeAlive(CThrownBullet *bullet) {
    ActiveGrenade record;
    record.grenade = bullet;
    record.field00 = 0;
    record.soldier = 0;
    if (g_ActiveGrenades.count < g_ActiveGrenades.capacity)
        g_ActiveGrenades.push_back(record);
}

void DebugMsg(const char *, ...);

struct GrenadeResponseScriptView {
    unsigned char unknown00[0x88];
    CThrownBullet *grenade;
};

void CGrenadeResponseBehavior::GrenadeDestroyed(CThrownBullet *bullet) {
    DebugMsg("Grenade destroyed %p\n", bullet);
    RespondingAIs::iterator it;
    for (it = g_RespondingAIs.begin(); it != g_RespondingAIs.end(); ++it) {
        CGrenadeResponseBehavior *response = *it;
        if (response->grenade != bullet)
            continue;
        GrenadeResponseScriptView *data = (GrenadeResponseScriptView *)
            response->aiObject->scriptObject->gameObject->GetScriptData();
        if (data->grenade == bullet)
            data->grenade = 0;
        if (!response->caught) {
            if (response->responseScript)
                BSObjectTriggerEvent(response->responseScript, 433, 0, 0, true);
            else
                response->heuristicScore = 0.0f;
            BSObjectTriggerEvent(response->aiObject->scriptObject, 268, 0, 0, true);
        }
        response->grenade = 0;
    }
    ActiveGrenades::iterator active;
    for (active = g_ActiveGrenades.begin(); active != g_ActiveGrenades.end(); ++active) {
        if ((*active).grenade == bullet) {
            g_ActiveGrenades.erase(active);
            break;
        }
    }
}

int CGrenadeResponseBehavior::IsBeingHandled(CThrownBullet *bullet) {
    ActiveGrenades::iterator it;
    for (it = g_ActiveGrenades.begin(); it != g_ActiveGrenades.end(); ++it) {
        if ((*it).grenade == bullet) {
            if ((*it).soldier)
                return 1;
            return 0;
        }
    }
    return 0;
}
