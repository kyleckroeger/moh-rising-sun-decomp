// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "GrenadeResponseLists.h"
#include "ScriptTimers.h"

void DestroyBSObject(BSObject *);

CGrenadeResponseBehavior::CGrenadeResponseBehavior() {
    heuristicScore = 0.0f;
    responseEvent = -1;
    finished = 1;
    soldier = 0;
    responseScript = 0;
    grenade = 0;
    caught = 0;
    g_RespondingAIs.push_back(this);
}

CGrenadeResponseBehavior::~CGrenadeResponseBehavior() {
    RemoveActiveResponse(this);
    ActiveGrenades::iterator it;
    for (it = g_ActiveGrenades.begin(); it != g_ActiveGrenades.end(); ++it) {
        if ((*it).soldier == soldier) {
            (*it).soldier = 0;
            (*it).event = -1;
            SetGrenadeHandled((*it).grenade, false);
            break;
        }
    }
    if (responseScript) {
        DestroyBSObject(responseScript);
        responseScript = 0;
    }
}
