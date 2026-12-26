// AI-assisted reconstruction from GR8E69: the multiplayer bots' manager. Creating and naming the bots, and the camping
// points, mounted guns, health packs and team centres that they choose between. Function and variable names come from the
// symbol table; member names are inferred. See docs/Behaviors.md.
#include "profile.h"
#include "DwiContainers.h"
#include <map>
#include "GameObjects.h"
#include "CRC.h"
#include "AIBot.h"
#include "AISplinePath.h"
#include "TriggerObject.h"
#include <stdio.h>
#include <string.h>
#include "LevelAllocationScope.h"
#include "Toilet.h"
#include "GameSettings.h"
#include "SceneObjects.h"
#include "AIDoodad.h"
#include "AnimFactoryDefinition.h"
#include "ScriptStartup.h"
#include "ScriptTimers.h"
#include "ObjCreate.h"
#include "ObjCreateSoldier.h"
#include "ScriptRuntime.h"
#include "CameraShake.h"
#include "MathFun.h"
#include "AIFilterGlobal.h"
#include "SceneNode.h"
#include <stdlib.h>

extern int g_NumPlayers, g_bTeamDM;
extern CAnimObjectFactory g_AnimObjFactory;
extern CDumpObjectContainer g_DumpObjectContainer;
void InitBotAreaData();
void CleanBotAreaData();
void FindJumpConnections2();
void InitAreaEdges();
void ShrinkAreaMesh();
void FixDuplicateNames();
void *GetBotMem();
void *CreateBot(TriggerObject *, int, LevelFileContentsStruct_ *);
void ForceUpdateProximityTriggerStatus(BSGO_Basic *, bool);
void DebugMsg(const char *, ...);
unsigned char *CollisionTableEntry(EClsnId, EClsnId);
int SearchForClosestMachineGun(ISceneNode *, float);

int g_NumBotsCreated = 0;
CBotMan g_BotMan;
BSGO_Soldier g_BotScript[7];
char *g_pBots[7];
static int s_BotMemSize;
void *g_pBotMem = 0;

void DestroyBots() {
    // Destroy in place. BotClean releases the shared allocation separately.
    for (int i = 0; i < g_NumBotsCreated; ++i) {
        if (g_pBots[i])
            ((ISceneNode *)g_pBots[i])->~ISceneNode();
        g_pBots[i] = 0;
    }
    g_NumBotsCreated = 0;
}

void BotSetup() {
    if (g_NumBotsCreated > 0) {
        g_BotMan.resetFlag = 0;
        InitBotAreaData();
        g_BotMan.SetupCampingPoints();
        FindJumpConnections2();
        InitAreaEdges();
        ShrinkAreaMesh();
    }
}

void BotClean() {
    CleanBotAreaData();
    DestroyBots();
    if (g_pBotMem) {
        DWI_free(g_pBotMem);
        g_pBotMem = 0;
    }
}

void BotRestart() {
    BotClean();
    g_NumBotsCreated = 0;
    g_BotMan.clock = 0.0f;
}

void *GetBotMem() {
    int size = 11568;
    s_BotMemSize = size;
    char *mem = (char *)g_pBotMem + g_NumBotsCreated * size;
    g_pBots[g_NumBotsCreated] = mem;
    return mem;
}

struct BotName {
    char name[12];
    signed char count;
};

void FixDuplicateNames() {
    if (g_NumBotsCreated <= 0)
        return;
    BotName names[7];
    for (int i = 0; i < 7; ++i) {
        names[i].name[0] = 0;
        names[i].count = 0;
    }

    int unique = 0;
    for (int i = 0; i < g_NumBotsCreated; ++i) {
        const char *name = ((IMovingSceneNode *)g_pBots[i])->GetName();
        int add = 1;
        for (int j = 0; j < unique; ++j) {
            if (strcmp(names[j].name, name) == 0) {
                names[j].count++;
                add = 0;
                break;
            }
        }
        if (add) {
            strcpy(names[unique].name, name);
            names[unique].count = 1;
            unique++;
        }
    }

    // Number duplicates in descending order. The last keeps its original name.
    char buffer[11] = "";
    for (int i = 0; i < g_NumBotsCreated; ++i) {
        CBotObject *bot = (CBotObject *)g_pBots[i];
        const char *name = ((IMovingSceneNode *)bot)->GetName();
        for (int j = 0; j < unique; ++j) {
            if (strcmp(name, names[j].name) == 0) {
                if (names[j].count == 1)
                    break;

                if (strlen(name) > 9) {
                    strncpy(buffer, name, 9);
                    buffer[9] = '0' + names[j].count;
                    buffer[10] = 0;
                } else {
                    sprintf(buffer, "%s%d", name, names[j].count);
                }
                bot->SetName(buffer);
                names[j].count--;
                break;
            }
        }
    }
}

// Scoped view of a 20-byte entry in table_32140. The word at +4
// and the high bit at +0 both exclude a slot. Their meanings are unknown.
struct BotSlot {
    unsigned char flags;
    unsigned char unknown01[3];
    int field04;
    unsigned char unknown08[12];
};

void *CreateBots(TriggerObject *trigger) {
    LevelAllocationScope scope("CreateBots");
    int count = g_GameSettings.profile->players[0].unknown_2[0];
    // GetBotMem also sets s_BotMemSize before the first allocation.
    GetBotMem();
    int bytes = count * s_BotMemSize;
    if (!g_pBotMem)
        g_pBotMem = DWI_alloc("source/BOT/BotMan.cpp:258", bytes, 1024);
    BotSlot *slots = (BotSlot *)g_GameSettings.profile->table_32140;
    LevelFileContentsStruct_ *level = TLT_FindNextResourceByType((TLTResourceID)11, 0);
    void *last = 0;
    int index = 0;
    for (int i = 0; i < count; i++) {
        while (slots[index].field04 || (slots[index].flags & 0x80))
            ++index;
        last = CreateBot(trigger, index, level);
        ++index;
    }
    FixDuplicateNames();
    return last;
}

void *CreateBot(TriggerObject *trigger, int slot, LevelFileContentsStruct_ *characters) {
    int zero = 0;
    LevelAllocationScope scope("CreateBot");
    SUnknown32140 *slots = g_GameSettings.profile->table_32140;
    BSGO_Soldier *go = new BSGO_Soldier;
    AddObjectToList(go, (BSGO_Basic **)&g_pGermanList);
    LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)12, 0);
    int index = (signed char)slots[slot].unknown_0;
    LevelFileContentsStruct_ *entry = &characters[index];
    CBotObject *bot = (CBotObject *)g_AnimObjFactory.AllocateObject(resource->data[0]->values[index], BotClass);
    CAnimObject *node = (CAnimObject *)bot;
    node->SetCollisionId((EClsnId)(29 + (g_NumBotsCreated << 1)));
    CVector3 position(0.0f, 0.0f, 1000.0f);
    node->SetPosition(position);
    node->Yaw(0.0f);
    g_scene.Add(*node, 0);
    go->target.Assign((ISubject *)bot);
    go->proximityData[1] = zero;
    go->proximityData[0] = zero;
    go->proximityData[3] = zero;
    go->proximityData[2] = zero;
    go->scriptData.hitPoints = trigger->GetInt("HitPoints");
    CreateBSObject(trigger->GetChildScript(), &go->script, go, trigger, &go->scriptData.scriptState);
    node->SetScript(go->script);
    BSObjectTriggerEvent(go->script, 41, (void *)-1, 0, false);
    bot->InitAI();
    CSoldierObject *soldier = (CSoldierObject *)bot;
    soldier->SetCurrentWeapon(0, 0, false);
    bot->characterIndex = index;
    bot->SetName((const char *)entry->data[0]->value);
    bot->characterIndex = entry->data[1]->value;
    node->GetAIObject()->team = entry->data[2]->value;
    if (g_bTeamDM)
        soldier->flagTeam = node->GetAIObject()->team;
    int character = bot->characterIndex;
    const char *name = node->GetName();
    DebugMsg("Bot %d : %s, Team : %s \n", character, name,
             node->GetAIObject()->team == 1 ? "TEAM_ALLIED" : "TEAM_AXIS");

    bot->character.aimSkill = entry->data[3]->scalar;
    bot->character.skills[0] = entry->data[4]->scalar;
    bot->character.skills[1] = entry->data[5]->scalar;
    bot->character.skills[2] = entry->data[6]->scalar;
    bot->character.skills[3] = entry->data[7]->scalar;
    bot->character.skills[4] = entry->data[8]->scalar;
    bot->character.skills[5] = entry->data[9]->scalar;
    bot->character.skills[6] = entry->data[10]->scalar;
    bot->character.burstSkill = entry->data[11]->scalar;
    bot->character.field44 = entry->data[12]->scalar;
    bot->character.field3c = 1.0f;
    CAISoldierDoodad *doodad = &soldier->aiDoodad;
    CVector3 translation;
    translation.Set(0.0f, 0.0f, 1.0f);
    doodad->SetUpperTranslation(translation);
    doodad->SetUpperXAngleDifference(-1.2217306f, 1.5707965f);
    doodad->SetUpperZAngleDifference(-0.3490659f, 0.3490659f);
    ForceUpdateProximityTriggerStatus(go, false);
    bot->SetPlayerIndex(g_NumPlayers + g_NumBotsCreated - 1);
    return go;
}

struct SceneNodeLinkView {
    unsigned char unknown_00[0x1c];
    ISceneNode *next;
};

void CBotMan::Init() {
    int actors = 0;
    int botIndex = 0;
    mmgCount = 0;
    for (int i = 0; i < 8; ++i) {
        enemies[i] = 0;
        bots[i] = 0;
    }
    for (int i = 0; i < 8; ++i) {
        (mmgs + i)->gun = 0;
        (mmgs + i)->field08 = 0;
    }
    for (ISceneNode *node = g_scene.firstNode; node; node = ((SceneNodeLinkView *)node)->next) {
        if (node->AsBotObject() || node->AsPlayerObject()) {
            enemies[actors++] = node->GetAIObject();
            if (node->AsBotObject()) {
                CBotObject *bot = (CBotObject *)node;
                bot->botId = botIndex;
                bots[botIndex++] = bot;
            }
        } else if (node->AsStaticObject()) {
            CStaticObject *object = node->AsStaticObject();
            BSObject *script = (BSObject *)((ISceneNode *)object)->GetScriptObject();
            if (script && strcmp("Type11", script->scriptClass->name) == 0) {
                SetupMMG(mmgCount, object, script);
                mmgCount++;
            }
        }
    }
    enemyCount = actors;
    clock = 0.0f;
    for (int i = 0; i < 7; ++i) {
        for (int j = 0; j < 7; ++j) {
            unsigned char *entry = CollisionTableEntry((EClsnId)(31 + 2 * i), (EClsnId)(32 + 2 * j));
            if (i != j)
                *entry = 2;
            entry = CollisionTableEntry((EClsnId)(31 + 2 * i), (EClsnId)(31 + 2 * j));
            if (i != j)
                *entry = 1;
        }
    }
    InitBotAttributes();
}

// The clock runs in sixtieths of a second of its input; the first update with a bot created runs Init.
void CBotMan::Update(float frames) {
    if (!resetFlag && g_NumBotsCreated > 0) {
        Init();
        resetFlag = 1;
    }
    clock += frames * 0.016666668f;
}

static inline void Negate(CVector3 &out, const CVector3 &v) {
    out.x = -v.x;
    out.y = -v.y;
    out.z = -v.z;
}

void CBotMan::SetupMMG(int index, CStaticObject *object, BSObject *script) {
    static float MGOffset = -1.5f;
    MMG_Info &info = mmgs[index];
    info.gun = object;
    TriggerObject *source = script->nativeObject;
    // The spelling of the first key comes from the game.
    info.verticalLimit = MathFunClamp(source->GetFloat("MaxVerticleAngle"), 0.0f, 45.0f) * 0.017453294f;
    info.horizontalLimit = MathFunClamp(source->GetFloat("MaxHorizontalAngle"), 0.0f, 45.0f) * 0.017453294f;

    CMatrix rotation;
    CMatrix *m = &rotation;
    source->GetRotationMatrix(*m);
    float x, y, z;
    m->ToEulerXYZ(x, y, z);
    info.angleZ = z;
    info.angleY = y;
    CVector3 right = m->GetRight();
    right.z = 0.0f;
    info.firstAxis = right;
    info.firstAxis.RotateAboutZ(info.horizontalLimit);
    Negate(info.secondAxis, right);
    info.secondAxis.RotateAboutZ(-info.horizontalLimit);

    ISceneNode *node = (ISceneNode *)object;
    CVector3 forward;
    node->GetForward(forward);
    CVector3 offset(forward);
    offset *= MGOffset;
    node->GetPosition(info.position);
    info.position += offset;
    int closest = SearchForClosestMachineGun(node, 10.0f);
    if (closest >= 0) {
        info.trigger = g_pMGTriggerObject[closest].sourceTrigger;
    } else {
        info.trigger = 0;
        DebugMsg("MMG StandPoint missing?\n");
    }
}

CVector3 *CampingPoint::GetLookat(unsigned char index) {
    return &g_BotMan.lookats[lookatIndices[index]].position;
}

static inline void Raise(CVector3 &point, float delta) { point.z += delta; }

void CBotMan::SetupCampingPoints() {
    static float CP_HEIGHT_OFFSET = 1.0f;
    unsigned int i;
    campingPointCount = 0;
    lookatCount = 0;
    for (i = 0; i < g_pNumTriggers; ++i) {
        TriggerObject &trigger = g_pTriggerObjects[i];
        if (strcmp(trigger.GetClassName(), "CampingPoint") == 0) {
            CampingPoint &point = campingPoints[campingPointCount];
            trigger.GetPosition(point.position);
            point.group = trigger.GetInt("ID");
            point.type = trigger.GetInt("StandHeight");
            point.lookatCount = 0;
            point.range = 0.0f;
            campingPointCount++;
        }
    }
    for (i = 0; i < g_pNumTriggers; ++i) {
        TriggerObject &trigger = g_pTriggerObjects[i];
        if (strcmp(trigger.GetClassName(), "CampingLookAt") == 0) {
            CampingLookat &target = lookats[lookatCount];
            trigger.GetPosition(target.position);
            target.group = trigger.GetInt("ID");
            target.position.w = trigger.GetFloat("weight");
            lookatCount++;
        }
    }
    for (i = 0; i < campingPointCount; ++i) {
        CampingPoint &point = campingPoints[i];
        CVector3 eye(point.position);
        Raise(eye, CP_HEIGHT_OFFSET);
        for (unsigned int j = 0; j < lookatCount; ++j) {
            CampingLookat &target = lookats[j];
            CVector3 goal(target.position);
            goal.z += CP_HEIGHT_OFFSET;
            if (target.group == point.group || target.group == 255) {
                int blocked = 0;
                if (target.group == 255)
                    blocked = CAIFilterGlobal::CheckVisionLineToEnvironment(eye, goal, 0, 0);
                if (!blocked && point.lookatCount < 8) {
                    point.lookatIndices[point.lookatCount++] = j;
                    float distance = goal.DistanceXY(eye);
                    if (!(distance <= point.range))
                        point.range = distance;
                }
            }
        }
    }
}

int CBotMan::FindCampingPoint(CBotObject *bot) {
    float best = 9999999.0f;
    CVector3 position;
    int chosen = -1;
    int lastGroup = -1;
    ((ISceneNode *)bot)->GetPosition(position);
    if (bot->currentCampingPoint >= 0)
        lastGroup = campingPoints[bot->currentCampingPoint].group;
    bool random = (rand() & 255) <= 127;
    for (unsigned int i = 0; i < campingPointCount; i++) {
        CampingPoint &point = campingPoints[i];
        if (point.group != lastGroup && point.lookatCount && !CampingPointInUseByTeammate(bot, i)) {
            float score = random ? MathFunRandomReal(0.0f, 100.0f) : position.DistanceSquared(point.position);
            if (!(score >= best)) {
                best = score;
                chosen = i;
            }
        }
    }
    return chosen;
}

int CBotMan::CampingPointInUseByTeammate(CBotObject *bot, int index) {
    if (g_bTeamDM) {
        CVector3 position;
        ((ISceneNode *)bot)->GetPosition(position);
        if (!(campingPoints[index].position.DistanceSquaredXY(position) >= 100.0f)) {
            int team = ((IMovingSceneNode *)bot)->GetTeam();
            for (int i = 0; i < g_NumBotsCreated; i++) {
                CBotObject *other = bots[i];
                if (other != bot && ((IMovingSceneNode *)other)->GetTeam() == team && other->fireBlockState == 6 &&
                    other->currentCampingPoint == index)
                    return 1;
            }
        }
    }
    return 0;
}

float CBotMan::FindClosestHealthPack(CBotObject *bot, CVector3 &found) {
    float best = 1.0e9f;
    CVector3 position;
    int any = 0;
    ((ISceneNode *)bot)->GetPosition(position);
    for (DumpObject *object = g_DumpObjectContainer.GetFirstDumpObject(); object;
         object = g_DumpObjectContainer.GetNextDumpObject(object)) {
        if (object->pickup.value20 == 1) {
            CVector3 where;
            ((ISceneNode *)object->object)->GetPosition(where);
            float distance = where.DistanceSquaredXY(position);
            if (!(distance >= best)) {
                best = distance;
                any = 1;
                found = where;
            }
        }
    }
    float result;
    if (!any)
        result = -1.0f;
    else
        result = best;
    return result;
}

float CBotMan::CalcMMGScore(CBotObject *bot, unsigned long index, CVector3 &gunPosition) {
    static float MAX_MMG_DIST = 25.0f;
    float score = -1.0f;
    if (mmgCount) {
        MMG_Info *mmg = &mmgs[index % mmgCount];
        if (!mmg->IsInUse()) {
            CVector3 position;
            gunPosition = mmg->position;
            ((ISceneNode *)bot)->GetPosition(position);
            float distance = position.DistanceXY(gunPosition);
            if (!(distance >= MAX_MMG_DIST) && bot->enemyInView) {
                CVector3 enemy(bot->enemyInView->position);
                CVector3 toEnemy(enemy);
                toEnemy -= gunPosition;
                float first = mmg->firstAxis.x * toEnemy.x + mmg->firstAxis.y * toEnemy.y;
                float second = mmg->secondAxis.x * toEnemy.x + mmg->secondAxis.y * toEnemy.y;
                if (!(first <= 0.0f) && !(second <= 0.0f)) {
                    float least = second;
                    if (!(least <= first))
                        least = first;
                    score = least - distance;
                }
            }
        }
    }
    return score;
}

int MMG_Info::IsInUse() {
    if (trigger)
        return IsMGUsed(trigger);
    return 0;
}

void MMG_Info::SetInUse(bool used) {
    if (trigger)
        MarkMGAsUsed(trigger, used);
}

int CBotMan::FindMMG(CBotObject *bot) {
    if (!mmgCount)
        return -1;
    float best = 9999999.0f;
    CVector3 position;
    int chosen = -1;
    ((ISceneNode *)bot)->GetPosition(position);
    for (unsigned int i = 0; i < mmgCount; i++) {
        if ((int)i != bot->mmgIndex && !g_BotMan.GetMMG(i)->IsInUse()) {
            CVector3 where;
            ((ISceneNode *)g_BotMan.GetMMG(i)->gun)->GetPosition(where);
            float distance = where.DistanceSquaredXY(position);
            if (!(distance >= best)) {
                best = distance;
                chosen = i;
            }
        }
    }
    return chosen;
}

int CBotMan::InitBotAttributes() {
    int count = g_GameSettings.profile->players[0].unknown_2[0];
    if (!count)
        return 0;
    for (int i = 0; i < count; i++) {
        CBotObject *bot = bots[i];
        for (int j = 0; j < 4; j++) {
            bot->attributesA[j] = 0.0f;
            bot->attributesB[j] = 0.0f;
        }
    }
    return 1;
}

CVector3 CBotMan::CalcTeamCentre(int team) {
    CVector3 sum;
    sum.Zero();
    int count = 0;
    for (int i = 0; i < g_NumBotsCreated; ++i) {
        CBotObject *bot = g_BotMan.bots[i];
        if (((IMovingSceneNode *)bot)->GetTeam() == team && bot->fireBlockState) {
            CVector3 position;
            ((ISceneNode *)bot)->GetPosition(position);
            sum += position;
            count++;
            if (bot->fireBlockState == 2 && bot->combatMode == 4)
                continue;
            // This second point contributes independently to the divisor.
            const CVector3 &point = bot->field1b60;
            if (bot->field1b60.x != 0.0f || bot->field1b60.y != 0.0f) {
                sum += point;
                count++;
            }
        }
    }
    for (int i = 0; i < g_NumPlayers; ++i) {
        CPlayerObject *player = g_scene.GetPlayer(i);
        if (player && ((IMovingSceneNode *)player)->GetTeam() == team && player->aiObject) {
            sum += player->aiObject->physics.position;
            count++;
        }
    }
    if (count)
        sum *= 1.0f / count;
    return sum;
}
