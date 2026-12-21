// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "SceneObjects.h"
#include "AIDoodad.h"
#include "AnimFactoryDefinition.h"
#include "LevelAllocationScope.h"
#include "ScriptStartup.h"
#include "ScriptTimers.h"
#include "GameSettings.h"
#include "ObjCreate.h"
#include "ObjCreateSoldier.h"

extern template class WeakPtr<CSoldierObject, 8>;
extern CAnimObjectFactory g_AnimObjFactory;
extern int g_NumPlayers, g_NumBotsCreated, g_bTeamDM;
void ForceUpdateProximityTriggerStatus(BSGO_Basic *, bool);
void DebugMsg(const char *, ...);

// This label precedes the aligned pool of character data constants.
// A string literal would be merged into that pool by the compiler.
static const char allocationName[12] __attribute__((section(".rodata.alloc_name"), aligned(4))) =
    { 'C', 'r', 'e', 'a', 't', 'e', 'B', 'o', 't', 0 };

void *CreateBot(TriggerObject *trigger, int slot, LevelFileContentsStruct_ *characters) {
    int zero = 0;
    LevelAllocationScope scope(allocationName);
    SUnknown32140 *slots = g_GameSettings.profile->table_32140;
    BSGO_Soldier *go = new BSGO_Soldier;
    AddObjectToList(go, (BSGO_Basic **)&g_pGermanList);
    LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)12, 0);
    int index = (signed char)slots[slot].unknown_0;
    LevelFileContentsStruct_ *entry = &characters[index];
    CBotObject *bot = (CBotObject *)g_AnimObjFactory.AllocateObject(resource->data[0]->values[index], BotClass);
    CAnimObjectInterface *node = (CAnimObjectInterface *)bot;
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
    CAISoldierDoodad *doodad = (CAISoldierDoodad *)soldier->aiDoodad;
    CVector3 translation;
    translation.Set(0.0f, 0.0f, 1.0f);
    doodad->SetUpperTranslation(translation);
    doodad->SetUpperXAngleDifference(-1.2217306f, 1.5707965f);
    doodad->SetUpperZAngleDifference(-0.3490659f, 0.3490659f);
    ForceUpdateProximityTriggerStatus(go, false);
    bot->SetPlayerIndex(g_NumPlayers + g_NumBotsCreated - 1);
    return go;
}
