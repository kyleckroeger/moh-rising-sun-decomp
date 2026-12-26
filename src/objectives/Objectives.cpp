// AI-assisted reconstruction from GR8E69 Objectives.cpp: the mission's objectives and their list in the pause menu. See
// docs/Objectives.md.
#include "profile.h"
#include <map>
#include "FEngStandard.h"
#include "FEString.h"
#include "FEHash.h"
#include "FEPackage.h"
#include "FEScript.h"
#include "FEColor.h"
#include "GameSettings.h"
#include "Objectives.h"
#include <stdio.h>

CPlayerObjectives g_Objectives;

CPlayerObjectives::CPlayerObjectives() { Reset(); }

void CPlayerObjectives::Reset() {
    mainCount = 0;
    bonusCount = 0;
    field_d0 = 1;
    for (int i = 0; i < 10; i++) {
        objectives[i].shown = 0;
        objectives[i].completed = 0;
        objectives[i].bonus = 0;
        objectives[i].prompt = 0;
    }
}

// Objective numbers are one-based. Reject zero via unsigned underflow.
#define OBJECTIVE_INDEX_OR_RETURN(id) \
    do {                              \
        if (--(id) >= 10)             \
            return;                   \
    } while (false)

void CPlayerObjectives::AddObjective(unsigned int id, unsigned int message, bool bonus, bool shown, bool completed) {
    OBJECTIVE_INDEX_OR_RETURN(id);
    objectives[id].prompt = g_pPopUpMessageHandler->tables[0].GetString(message);
    objectives[id].completed = completed;
    objectives[id].promptLength = g_pPopUpMessageHandler->tables[0].GetStringLength(message);
    objectives[id].bonus = bonus;
    objectives[id].shown = shown;
    if (bonus) ++bonusCount;
    else ++mainCount;
}
void CPlayerObjectives::ShowObjective(unsigned int id) {
    OBJECTIVE_INDEX_OR_RETURN(id);
    objectives[id].shown = 1;
}

void CPlayerObjectives::ChangeObjectivePrompt(unsigned int id, unsigned int message) {
    OBJECTIVE_INDEX_OR_RETURN(id);
    objectives[id].prompt = g_pPopUpMessageHandler->tables[0].GetString(message);
}

void CPlayerObjectives::SetObjectiveStatus(unsigned int id, bool completed) {
    unsigned int index = id - 1;
    if (index > 9)
        return;
    objectives[index].completed = completed;
}

int CPlayerObjectives::GetObjectiveStatus(unsigned int id) {
    unsigned int index = id - 1;
    if (index > 9)
        return 0;
    return objectives[index].completed;
}

int CPlayerObjectives::GetNumCompletedObjectives() {
    int count = 0;
    for (int i = 0; i < 10; i++)
        if (objectives[i].completed && !objectives[i].bonus)
            count++;
    return count;
}

int CPlayerObjectives::CheckIfAllMainObjectivsAreCompleted() { return GetNumCompletedObjectives() == mainCount; }

int CPlayerObjectives::GetNumBonusObjectives() { return bonusCount; }

int CPlayerObjectives::GetNumCompletedBonusObjectives() {
    int count = 0;
    for (int i = 0; i < 10; i++)
        if (objectives[i].completed && objectives[i].bonus)
            count++;
    return count;
}

void UpdateObjectBaseKeyColor(FEObject *object, FEColor &color) {
    FEColor hidden(color);
    hidden.a = 0;
    object->FindScript(FEHashUpper("Display"))->FindTrack(FEKeyTrackIndex0)->SetKeyValueAt(-1, color);
    object->FindScript(FEHashUpper("Hide"))->FindTrack(FEKeyTrackIndex0)->SetKeyValueAt(-1, hidden);
}

static inline void RunScript(FEObject *object, const char *name) {
    FEScript *script = object->FindScript(FEHashUpper(name));
    if (script) object->SetScript(script, false);
}
void CPlayerObjectives::UpdateUI(FEPackage *package) {
    char label[64];
    if (field_d0) {
        FEObject *choreo = package->FindObjectByName("Objectives choreo");
        if (choreo) {
            RunScript(choreo, "Init");
            field_d0 = 0;
        }
    }
    int row = 1;
    for (unsigned int i = 0; i < 10; ++i) {
        if (!objectives[i].shown) continue;
        FEColor color;
        if (objectives[i].bonus) {
            color.r = 32;
            color.g = 255;
            color.b = 32;
            color.a = 255;
        } else {
            color.r = 255;
            color.g = 255;
            color.b = 255;
            color.a = 255;
        }
        sprintf(label, "Objective string %d", row);
        FEString *text = (FEString *)package->FindObjectByName(label);
        if (text) {
            text->text = objectives[i].prompt;
            text->flags |= 0x00400000;
            UpdateObjectBaseKeyColor(text, color);
            RunScript(text, "Display");
        }
        sprintf(label, "Objective checkedbox %d", row);
        FEObject *checked = package->FindObjectByName(label);
        if (checked) {
            UpdateObjectBaseKeyColor(checked, color);
            FEScript *script;
            if (objectives[i].completed) script = checked->FindScript(FEHashUpper("Display"));
            else script = checked->FindScript(FEHashUpper("Hide"));
            if (script) checked->SetScript(script, false);
        }
        sprintf(label, "Objective clearbox %d", row);
        FEObject *clear = package->FindObjectByName(label);
        if (clear) {
            UpdateObjectBaseKeyColor(clear, color);
            FEScript *script;
            if (objectives[i].completed) script = clear->FindScript(FEHashUpper("Hide"));
            else script = clear->FindScript(FEHashUpper("Display"));
            if (script) clear->SetScript(script, false);
        }
        ++row;
    }
}

// Saves or loads each objective's state.
void CPlayerObjectives::Serialize() {
    int count = 10;
    g_GameSettings.SerializeValue(count, 6);
    for (unsigned int i = 0; i <= 9; i++) {
        g_GameSettings.SerializeValue((bool &)objectives[i].completed);
        g_GameSettings.SerializeValue((bool &)objectives[i].shown);
    }
}
