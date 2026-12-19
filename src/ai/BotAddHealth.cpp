// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "ObjCreate.h"

int CBotObject::AddHealth(int amount) {
    float hp = ((BSGO_Soldier *)aiObject->filter->GetBSGO())->scriptData.hitPoints;
    int benefit = hp < aiObject->maxHitPoints;
    hp += amount;
    if (!(hp <= aiObject->maxHitPoints))
        hp = (int)aiObject->maxHitPoints;
    ((BSGO_Soldier *)aiObject->filter->GetBSGO())->scriptData.hitPoints = hp;
    wantHealth = 0;
    return benefit;
}
