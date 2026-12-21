// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "AIDoodad.h"
#include "SceneObjects.h"
#include "StringCRC.h"

extern int g_bUseWeaponSet;
extern SGraphPair Aim_Response[];

void CBotObject::InitAI() {
    CSoldierObject *soldier = (CSoldierObject *)this;
    ((CAISoldierDoodad *)soldier->aiDoodad)->Init(this);
    soldier->InitAI2();
    aiObject->areaPathFinding.spline = (CSplinePath *)splineStorage;
    if (g_bUseWeaponSet)
        AddWeaponSet();
    else {
        soldier->AddWeapon(0, GetStringCRC("M1Garand"), 99);
        soldier->AddWeapon(1, 0x00ade017, 120);
        soldier->AddWeapon(3, 0x72086336, 32);
        soldier->AddWeapon(2, GetStringCRC("NpcWpn_type97Grenade"), 20);
    }

    enemyInView = 0;
    for (unsigned int i = 0; i < 4; ++i)
        weapons[i].Init(soldier->GetWeapon(i), &character);
    aimResponse.Set(Aim_Response, 21);
    moveState = 0;
    visionIndex = 0;
    grenadePending = 0;
    fireAtEnemy = 0;
    jump = 0;
    botId = 0;
    threatCount = 0;
    fireMMG = 0;
    field1ec0 = -1;
    combatTimer = -1.0f;
    field1c48 = 0.0f;
    fireDelay = -1.0f;
    reloadEndTime = -1.0f;
    grenadeDistanceSquared = -1.0f;
    grenadeDelay = -1.0f;
    aimStart = 0.0f;
    field1e90 = 0.0f;
    field1ee8 = 0.0f;
    mmgTime = 0.0f;
    grenadeShootValue = 0.0f;
    InitStates();
    ClearEvents();
}
