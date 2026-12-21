// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"

void CBotObject::InitStates() {
    stateUpdates[BotStateDead] = &CBotObject::BS_Dead;
    stateUpdates[BotStateGoto] = &CBotObject::BS_Goto;
    stateUpdates[BotStateCombat] = &CBotObject::BS_Combat;
    stateUpdates[BotStateRetreat] = &CBotObject::BS_Retreat;
    stateUpdates[BotStateChase] = &CBotObject::BS_Chase;
    stateUpdates[BotStateUseMMG] = &CBotObject::BS_UseMMG;
    stateUpdates[BotStateCamp] = &CBotObject::BS_Camp;
    stateUpdates[BotStateRecover] = &CBotObject::BS_Recover;
    for (int i = 0; i < 8; ++i) {
        stateEntries[i] = 0;
        stateExits[i] = 0;
    }
    stateEntries[BotStateDead] = &CBotObject::BS_Enter_Dead;
    stateEntries[BotStateGoto] = &CBotObject::BS_Enter_Goto;
    stateEntries[BotStateCombat] = &CBotObject::BS_Enter_Combat;
    stateEntries[BotStateChase] = &CBotObject::BS_Enter_Chase;
    stateEntries[BotStateRetreat] = &CBotObject::BS_Enter_Retreat;
    stateEntries[BotStateUseMMG] = &CBotObject::BS_Enter_UseMMG;
    stateEntries[BotStateCamp] = &CBotObject::BS_Enter_Camp;
    stateEntries[BotStateRecover] = &CBotObject::BS_Enter_Recover;
    stateExits[BotStateUseMMG] = &CBotObject::BS_Exit_UseMMG;
    stateExits[BotStateCamp] = &CBotObject::BS_Exit_Camp;

    wantWeapon = wantHealth = wantAmmo = 0;
    ChangeState(BotStateDead, "Begin");
}
