// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "Weapon.h"

extern int g_logicalFrameNum;
extern float MMG_FIRE_DELAY;

void CBotObject::UpdateAI(float dt) {
    static float DAMAGE_DROP_RATE = 1.0f / 60.0f;
    ((CSoldierObject *)this)->CSoldierObject::UpdateAI(dt);
    if ((botId ^ g_logicalFrameNum) & 1) {
        float step = dt + dt;
        if (!weapons[currentWeaponIndex].weapon) {
            for (int i = 0; i < 4; ++i)
                if (weapons[i].weapon)
                    ((CSoldierObject *)this)->SetCurrentWeapon(i, 0, false);
        }
        PathUpdate();
        if (!(field1e70 <= 0.0f) && !(GetClock() <= field1e74)) {
            reactionTime += field1e70;
            field1e70 = 0.0f;
            field1e74 = -1.0f;
        }
        if (!(reactionTime <= 0.0f))
            reactionTime -= step * DAMAGE_DROP_RATE;
        UpdateEnemyInfo(step);
        ChooseWeapon();
        GrenadeCheck();
        if (!(fireDelay < 0.0f) && !(GetClock() <= fireDelay))
            fireDelay = -1.0f;
        if (!(reloadEndTime < 0.0f) && !(GetClock() <= reloadEndTime)) {
            reloadEndTime = -1.0f;
            ((CSoldierObject *)this)->GetCurrentWeapon()->DoneReloading();
        }
        ProcessState();
        UpdateTargetting();
        if (fireAtEnemy && CanFireWeapon())
            ShootEnemy();
        else
            ((CSoldierObject *)this)->GetCurrentWeapon()->Shoot((EWeaponShootType)1, 0.0f, -1.0f);
        fireAtEnemy = 0;
    }
    if (fireMMG) {
        if (!(mmgTime >= 0.0f))
            mmgTime += dt;
        else if (mmgIndex != -1) {
            ((CSoldierObject *)this)->FireMMG((CStaticObject *)g_BotMan.GetMMG(mmgIndex)->gun);
            mmgTime -= MMG_FIRE_DELAY;
        }
    }
    fireMMG = 0;
    CalcMove(dt);
    ClearEvents();
}
