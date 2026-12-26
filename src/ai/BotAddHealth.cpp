// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "ObjCreate.h"

int CBotObject::AddHealth(int amount) {
    float hp = ((BSGO_Soldier *)aiObject->filter->GetBSGO())->scriptData.hitPoints;
    int benefit = hp < ((CAISoldierObject *)aiObject)->maxHealth;
    hp += amount;
    if (!(hp <= ((CAISoldierObject *)aiObject)->maxHealth))
        hp = (int)((CAISoldierObject *)aiObject)->maxHealth;
    ((BSGO_Soldier *)aiObject->filter->GetBSGO())->scriptData.hitPoints = hp;
    wantHealth = 0;
    return benefit;
}
