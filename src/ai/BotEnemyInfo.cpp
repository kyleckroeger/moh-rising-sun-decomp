// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "Weapon.h"
#include "Capsule.h"
#include "ScriptRuntime.h"
#include "CameraShake.h"
#include <string.h>
extern "C" int strcasecmp(const char *, const char *);

float CBotObject::GetValue(const char *key) {
    if (!strcmp(key, "MoveType"))
        return moveType;
    if (!strcasecmp(key, "PostureType")) {
        static float CROUCH_HEIGHT = -0.125f;
        static float STAND_HEIGHT = -0.5f;
        CVolCapsule *volume = (CVolCapsule *)localVolumeType0;
        if (crouching)
            volume->line = CLine3(CVector3(0.0f, 0.0f, CROUCH_HEIGHT),
                                 CVector3(0.0f, 0.0f, 0.5f));
        else
            volume->line = CLine3(CVector3(0.0f, 0.0f, STAND_HEIGHT),
                                 CVector3(0.0f, 0.0f, 0.5f));
        if (!crouching)
            return 1.0f;
        return 0.0f;
    }
    if (!strcmp(key, "WeaponType")) {
        CSoldierObject *soldier = (CSoldierObject *)this;
        int type = 0;
        if (soldier->GetCurrentWeapon())
            type = soldier->GetCurrentWeapon()->properties->weaponType;
        return type == 1 ? 0.0f : 1.0f;
    }
    if (!strcasecmp(key, "Pitch"))
        return 0.0f;
    if (!strcasecmp(key, "Yaw"))
        return 0.0f;
    return 0.0f;
}

void BotEvent(BSObject *object, unsigned short event, void *data) {
    ((CBotObject *)object->gameObject->GetSceneNode())->HandleEvent(event, data);
}

extern int g_bTeamDM;
extern int g_NumPlayers;

void CBotObject::UpdateEnemyInfo(float dt) {
    static int bIgnorePlayers = 0;
    static float NONVIS_PENALTY = 0.0f;
    static float DAMAGE_SCORE_FACTOR = 10.0f;
    CVector3 origin = aiObject->physics.position;
    float best = 10000.0f;
    float now = GetClock();
    previousEnemy = enemyInView;
    EnemyInfo *selected = 0;
    for (unsigned int i = 0; i < 8; ++i) {
        EnemyInfo *info = GetpEnemyInfo(i);
        CAIObject *enemy = GetEnemyAI(i);
        if (!(info->damage <= 0.0f))
            info->damage -= dt * (1.0f / 60.0f);
        if (!enemy || enemy == aiObject)
            continue;
        if (enemy->GetAIStatusVar((aistatus_var)11)) {
            info->damage = 0.0f;
            continue;
        }
        if (g_bTeamDM) {
            int team = ((IMovingSceneNode *)this)->GetTeam();
            if (enemy->team == team)
                continue;
        }
        if (bIgnorePlayers) {
            int found = 0;
            for (int j = 0; j < g_NumPlayers; ++j) {
                CPlayerObject *player = g_scene.GetPlayer(j);
                if (player && player->aiObject == enemy) {
                    found = 1;
                    break;
                }
            }
            if (found)
                continue;
        }
        CVector3 position = enemy->physics.position;
        CAIObject *other = (CAIObject *)enemy;
        bool crouching = other->IsCrouching();
        if (IsObjectInBotFieldOfView(position, 80.0f, 0.7853982f, crouching, info->inView)) {
            info->inView = 1;
            info->position = position;
            info->lastSeenTime = now;
            info->displacement = enemy->physics.displacement;
            if (info->displacement.x > 0.01f || info->displacement.y > 0.01f ||
                !(info->displacement.z <= 0.01f))
                info->lastMovedTime = now;
            info->score = info->distance = origin.Distance(enemy->physics.position);
        } else {
            info->inView = 0;
            info->score = 1000.0f;
        }
        if (!(info->damage <= 0.0f)) {
            if (!info->inView)
                info->score = info->distance + NONVIS_PENALTY;
            info->score -= info->damage * DAMAGE_SCORE_FACTOR;
        }
        int bonus = 0;
        if (other->IsPlayer()) {
            CPlayerObject *player = other->GetSceneNode()->AsPlayerObject();
            if (player && (player->pathFlags & 0x8000))
                bonus = 1;
        } else {
            CBotObject *bot = other->GetSceneNode()->AsBotObject();
            if (bot && bot->fireBlockState == 5)
                bonus = 1;
        }
        if (bonus)
            info->score -= info->distance * 0.5f;
        if (info == enemyInView)
            info->score -= 5.0f;
        if (!(info->score >= best) && info->lastSeenTime != -1.0f) {
            best = info->score;
            selected = info;
            enemyInView = selected;
            selected->ai = enemy;
        }
    }
}
