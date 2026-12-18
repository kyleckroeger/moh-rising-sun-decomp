// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "SceneObjects.h"
#include "ScriptTimers.h"

static const char hand[] __attribute__((section(".rodata.hand"), aligned(4))) = "rt_hand";

void CBotObject::BS_Enter_UseMMG() {
    campStartTime = GetClock();
    MMG_Info *mmg = g_BotMan.GetMMG(mmgIndex);
    ISceneNode *gun = (ISceneNode *)mmg->gun;
    mmg->SetInUse(true);
    BSObjectTriggerEvent(scriptObject, 366, 0, 0, false);
    SetMoveState((eBotMoveState)0);
    CSoldierObject *soldier = (CSoldierObject *)this;
    soldier->attachSlots[soldier->GetAttachPoint((char *)hand)].active = 0;
    CVector3 position, forward;
    gun->GetPosition(position);
    gun->GetForward(forward);
    position += forward;
    SetLookTarget(position);
    nextLookTime = -1.0f;
}

void CBotObject::BS_Exit_UseMMG() {
    CSoldierObject *soldier = (CSoldierObject *)this;
    soldier->attachSlots[soldier->GetAttachPoint((char *)hand)].active = 1;
    g_BotMan.GetMMG(mmgIndex)->SetInUse(false);
    BSObjectTriggerEvent(scriptObject, 367, 0, 0, false);
    reloadEndTime = -1.0f;
}
