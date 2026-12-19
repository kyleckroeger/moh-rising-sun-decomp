// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptRuntime.h"
#include "ScriptBuiltins.h"
#include "SceneNode.h"
#include "SceneObjects.h"
#include "Weapon.h"
#include "Bullet.h"
#include "Objectives.h"
#include "SoundPlaybackInit.h"
#include "CameraShake.h"
#include "GameSettings.h"
#include <stdio.h>
#include <string.h>

static inline float Height(const CVector3 &p) { return p.z; }

bool DoPositionCheck(BSObject *object, int mode, int limit, int, int, int, int *, int *) {
    float threshold = limit;
    CVector3 position;
    object->gameObject->GetSceneNode()->GetPosition(position);
    bool result = false;
    switch (mode) {
    case 0:
        if (!(position.x <= threshold))
            result = 1;
        break;
    case 1:
        if (!(position.x >= threshold))
            result = 1;
        break;
    case 2:
        if (!(position.y <= threshold))
            result = 1;
        break;
    case 3:
        if (!(position.y >= threshold))
            result = 1;
        break;
    case 4:
        if (!(Height(position) <= threshold))
            result = 1;
        break;
    case 5:
        if (!(Height(position) >= threshold))
            result = 1;
        break;
    }
    return result;
}

int GetWeaponInfoHelper(CWeapon *weapon, EWeaponInfo info) {
    switch (info) {
    case WeaponInfo0:
        return weapon->loadedAmmo;
    case WeaponInfo1:
        return weapon->properties->infoValue1;
    }
    return -1;
}

// Unrecognized event types leave all outputs untouched.
void GetAEMSStructureValues(int type, int *a, int *scaleIndex, int *c, int *size) {
    switch (type) {
    case 1:
        *a = 3;
        *scaleIndex = 5;
        *c = -1;
        *size = 32;
        break;
    case 3:
        *a = 3;
        *scaleIndex = 2;
        *c = -1;
        *size = 20;
        break;
    case 4:
        *a = 4;
        *scaleIndex = 5;
        *c = -1;
        *size = 28;
        break;
    case 6:
        *a = 2;
        *scaleIndex = 3;
        *c = -1;
        *size = 16;
        break;
    case 7:
        *a = 4;
        *scaleIndex = 5;
        *c = -1;
        *size = 40;
        break;
    case 8:
        *a = 3;
        *scaleIndex = 4;
        *c = -1;
        *size = 24;
        break;
    case 14:
        *a = 4;
        *scaleIndex = 5;
        *c = -1;
        *size = 40;
        break;
    case 15:
        *a = 3;
        *scaleIndex = 4;
        *c = -1;
        *size = 24;
        break;
    case 16:
        *a = 3;
        *scaleIndex = 2;
        *c = 1;
        *size = 24;
        break;
    }
}

EClsnId GetCollisionIDFromScriptCollisionType(EScriptCollisionType type, ETeam team) {
    int id = -1;
    switch (type) {
    case 0:
        break;
    case 1:
        if (team == 1)
            id = 5;
        else if (team == 2)
            id = 2;
        else
            id = 7;
        break;
    case 2:
        id = 0;
        break;
    case 3:
        id = 15;
        break;
    case 4:
        id = 17;
        break;
    case 5:
        id = 16;
        break;
    case 6:
        id = 19;
        break;
    case 7:
        id = 18;
        break;
    case 8:
        id = 20;
        break;
    case 9:
        id = 24;
        break;
    case 10:
        id = 26;
        break;
    case 11:
        id = 28;
        break;
    case 12:
        id = 27;
        break;
    case 13:
        id = 1;
        break;
    }
    return (EClsnId)id;
}

EClsnId GetCollisionIDFromScriptCollisionType(EPlayerCollisionType type) {
    int id = -1;
    switch (type) {
    case 0:
        id = 1;
        break;
    case 1:
        break;
    case 2:
        id = 21;
        break;
    }
    return (EClsnId)id;
}

extern int g_CurrentHintPrompts[20];
extern int g_numHints;
extern int g_lastHintDisplayed;

void BIFunc_AddTriggeredHint(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int hint = args[1];
    if (hint) {
        if (g_numHints <= 19) {
            g_CurrentHintPrompts[g_numHints] = hint;
            g_numHints++;
        } else {
            g_CurrentHintPrompts[g_lastHintDisplayed] = hint;
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_RemoveTriggeredHint(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int hint = args[1];
    if (hint) {
        int found = 0;
        for (int i = 0; i < g_numHints; i++) {
            if (!found && g_CurrentHintPrompts[i] == hint)
                found = 1;
            if (found && i != g_numHints - 1)
                g_CurrentHintPrompts[i] = g_CurrentHintPrompts[i + 1];
        }
        if (found)
            g_numHints--;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

unsigned int GetStringCRC(const char *);
void DisplayHintText(const char *);

static inline void SetAlias(SoundAliasEvent &event, const char *name) { event.alias = GetStringCRC(name); }

int DisplayHint() {
    if (!g_numHints) {
        DisplayHintText(g_pPopUpMessageHandler->tables[0].GetString(273));
    } else {
        int index = g_lastHintDisplayed + 1;
        if (index >= g_numHints)
            index = 0;
        DisplayHintText(g_pPopUpMessageHandler->tables[0].GetString(g_CurrentHintPrompts[index]));
        g_lastHintDisplayed = index;
    }
    SoundAliasEvent event;
    SetAlias(event, "Typewriter");
    event.SendEvent();
    return 1;
}

int GetMPWeaponPrompt(EScriptBulletType type) {
    switch (type) {
    case 7: return 188;
    case 0: return 189;
    case 4: return 190;
    case 8: return 191;
    case 9: return 192;
    case 11: return 196;
    case 12: return 197;
    case 5: return 198;
    case 13: return 199;
    case 14: return 200;
    case 15: return 201;
    case 16: return 204;
    case 17: return 205;
    case 6: return 206;
    case 18: return 207;
    case 19: return 210;
    case 20: return 213;
    case 2: return 214;
    case 1: return 216;
    case 21: return 218;
    case 22: return 219;
    case 23: return 220;
    case 3: return 221;
    case 24: return 222;
    case 29: return 223;
    case 30: return 224;
    case 31: return 225;
    case 25: return 1068;
    }
    return -1;
}

// Codex-assisted adaptation from Frontline src/game/bsbifunc.cpp (CC0).
// See docs/research/frontline-scripts.md for GR8E69 differences.

extern int g_bInMultiplayerMode;
extern int g_bTeamDM;

void BIFunc_UpdateFragCount(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *attackerObject = (BSObject *)*(*stack - (count - 1));
    EScriptBulletType bullet = (EScriptBulletType)*(*stack - (count - 2));
    if (g_bInMultiplayerMode) {
        if (!attackerObject)
            attackerObject = g_pBSObject;
        int team = 0;
        IMovingSceneNode *attacker = attackerObject->gameObject->GetSceneNode()->AsMovingNode();
        IMovingSceneNode *victim = g_pBSObject->gameObject->GetSceneNode()->AsMovingNode();
        g_GameSettings.Add_MPPlayerKilled(attacker, victim);
        char attackerName[40] = "";
        char victimName[40] = "";
        if (attacker->AsHierObject())
            strcpy(attackerName, "Tank");
        else {
            team = attacker->GetTeam();
            strcpy(attackerName, attacker->GetName());
        }
        int victimTeam = victim->GetTeam();
        strcpy(victimName, victim->GetName());
        int weapon = GetMPWeaponPrompt(bullet);
        char text[128];
        if (g_bTeamDM && team == victimTeam) {
            if (victim == attacker)
                goto selfKill;
            if (attacker->AsPlayerObject()) {
                sprintf(text, "%s%s", g_pPopUpMessageHandler->tables[0].GetString(1069),
                        victimName);
                appendMessageToPrompt(text, attacker->AsPlayerObject()->viewWord);
                displayPromptBuffer(attacker->AsPlayerObject()->promptSlot, -1.0f);
            }
            if (victim->AsPlayerObject()) {
                if (weapon >= 0) {
                    const char *prefix = g_pPopUpMessageHandler->tables[0].GetString(1070);
                    const char *separator = g_pPopUpMessageHandler->tables[0].GetString(1071);
                    sprintf(text, "%s%s%s%s", prefix, attackerName, separator,
                            g_pPopUpMessageHandler->tables[0].GetString(weapon));
                } else {
                    const char *prefix = g_pPopUpMessageHandler->tables[0].GetString(1070);
                    sprintf(text, "%s%s", prefix, attackerName);
                }
                appendMessageToPrompt(text, victim->AsPlayerObject()->viewWord);
                displayPromptBuffer(victim->AsPlayerObject()->promptSlot, -1.0f);
            }
        } else if (victim != attacker) {
            if (attacker->AsPlayerObject()) {
                sprintf(text, "%s%s", g_pPopUpMessageHandler->tables[0].GetString(1065),
                        victimName);
                appendMessageToPrompt(text, attacker->AsPlayerObject()->viewWord);
                displayPromptBuffer(attacker->AsPlayerObject()->promptSlot, -1.0f);
            }
            if (victim->AsPlayerObject()) {
                if (weapon >= 0) {
                    const char *prefix = g_pPopUpMessageHandler->tables[0].GetString(1066);
                    const char *separator = g_pPopUpMessageHandler->tables[0].GetString(1067);
                    sprintf(text, "%s%s%s%s", prefix, attackerName, separator,
                            g_pPopUpMessageHandler->tables[0].GetString(weapon));
                } else {
                    const char *prefix = g_pPopUpMessageHandler->tables[0].GetString(1066);
                    sprintf(text, "%s%s", prefix, attackerName);
                }
                appendMessageToPrompt(text, victim->AsPlayerObject()->viewWord);
                displayPromptBuffer(victim->AsPlayerObject()->promptSlot, -1.0f);
            }
        } else {
selfKill:
            if (attacker->AsPlayerObject()) {
                const char *msg = g_pPopUpMessageHandler->tables[0].GetString(1072);
                appendMessageToPrompt(msg, attacker->AsPlayerObject()->viewWord);
                displayPromptBuffer(attacker->AsPlayerObject()->promptSlot, -1.0f);
            }
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
