// AI-assisted reconstruction from GR8E69. See docs/TriggerObject.md.
#if defined(DECOMP_COMPARE)
#include "Proximity.h"
#include "CameraShake.h"
#include "SceneObjects.h"
#include "ObjCreate.h"

static int g_PopUpMsgTimer = 0;

static inline int Moving(const CStaticObject *object) {
    const CStaticObject::Flags &flags = object->flags;
    int moving = 0;
    if (flags.scriptMoving)
        moving = 1;
    else if (flags.scriptRotating)
        moving = 1;
    else if (flags.motionPlaying)
        moving = 1;
    return moving;
}

void UpdateProximityTriggerStatus() {
    if (g_PopUpMsgTimer > 0)
        --g_PopUpMsgTimer;
    int i = 0;
    while (i < g_scene.playerCount) {
        const int &slot = i;
        CPlayerObject *player = g_scene.GetPlayer(slot);
        const int next = slot + 1;
        if (player && player->flags.triggerChecks)
            UpdateProximityTriggerState((BSGO_Basic *)((char *)player + 0x10e0), false, false, false);
        i = next;
    }
    for (BSGO_Basic *p = (BSGO_Basic *)g_pGermanList; p; p = p->next)
        UpdateProximityTriggerState(p, true, false, false);
    for (BSGO_Basic *p = (BSGO_Basic *)g_pAnimatedMechList; p; p = p->next)
        UpdateProximityTriggerState(p, true, true, false);
    for (BSGO_Basic *p = (BSGO_Basic *)g_pBoxList; p; p = p->next) {
        CStaticObject *object = p->GetSceneNode()->AsStaticObject();
        if (object && Moving(object))
            UpdateProximityTriggerState(p, true, object->flags.unknown_20, false);
    }
    for (BSGO_Basic *p = (BSGO_Basic *)g_pTankList; p; p = p->next) {
        CHierObject *object = p->GetSceneNode()->AsHierObject();
        if (object && Moving(object))
            UpdateProximityTriggerState(p, true, false, false);
    }
}
#endif
