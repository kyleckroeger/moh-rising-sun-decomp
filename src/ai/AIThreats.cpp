// AI-assisted reconstruction from GR8E69. The threats an AI soldier reacts to. Class, method and enum names come from
// the symbol table, member names are inferred. See docs/Behaviors.md.
#include "profile.h"
#include "DwiContainers.h"
#include <map>
#include "GameObjects.h"
#include <stdlib.h>
#include "AIBehavior.h"
#include "ScriptTimers.h"
#include "AITargeting.h"
#include "SceneObjects.h"
#include "SceneNode.h"
#include "ScriptRuntime.h"
#include "BSGameObject.h"
#include "AISplinePath.h"

CAIThreat::CAIThreat() {
    position.Zero();
    type = ThreatNone;
    source = 0;
    directed = false;
}

CAIThreat::CAIThreat(ThreatType threatType, const CVector3 &threatPosition, BSObject *threatSource, bool threatDirected) {
    type = threatType;
    position = threatPosition;
    source = threatSource;
    directed = threatDirected;
}

CAIThreatEvaluation::CAIThreatEvaluation(CAISoldierObject *soldier, CAIPhysics *movement, BSObject *script)
    : aiObject((CAIObject *)soldier), physics(movement), scriptObject(script) {
    count = 0;
    mostImportant = 0;
    for (int i = 0; i < 15; ++i) {
        slots[i].used = 0;
        slots[i].score = 0.0f;
    }
}

void CAIThreatEvaluation::AddThreat(const CAIThreat &threat) {
    ScoreInitialThreat(InsertThreat(threat));
    Reevaluate();
}

void CAIThreatEvaluation::Reevaluate() {
    RankThreats();
    if (mostImportant && !mostImportant->reacted)
        ReactToThreat(mostImportant);
}

void CAIThreatEvaluation::AIDied(BSObject *object) {
    int notified = 0;
    for (int i = 0; i < 15; i++) {
        if (slots[i].used && slots[i].threat.source == object) {
            if (slots[i].reacted && !notified) {
                BSObjectTriggerEvent(scriptObject, 458, (void *)i, object, true);
                notified = 1;
            }
            ClearSlot(i);
        }
    }
    Reevaluate();
}

int CAIThreatEvaluation::HaveThreat() { return mostImportant != 0; }

CVector3 &CAIThreatEvaluation::GetPositionOfMostImportantThreat() { return mostImportant->threat.position; }

void CAIThreatEvaluation::Update(float dt) {
    for (int i = 0; i < 15; i++) {
        slots[i].score -= 0.01f;
        if (!(slots[i].score >= 0.0f))
            ClearSlot(i);
    }
    DebugDraw();
}

void CAIThreatEvaluation::FinishedInvestigation() {
    for (int i = 0; i < 15; i++) {
        if (slots[i].reacted)
            ClearSlot(i);
    }
    Reevaluate();
}

void CAIThreatEvaluation::AddCorpseThreat(BSObject *) {}

void CAIThreatEvaluation::OnStateChange(EAIHighLevelState previous, EAIHighLevelState next) {
    if (mostImportant) {
        if (next == 2 && previous != 3)
            ReactToThreat(mostImportant);
        else if (next == 3)
            ReactToThreat(mostImportant);
    }
}

int CAIThreatEvaluation::InsertThreat(const CAIThreat &threat) {
    for (int i = 0; i < 15; i++) {
        if (!slots[i].used) {
            InitializeSlot(i, threat);
            count++;
            return i;
        }
        if (slots[i].rank == 0 && count == 15) {
            InitializeSlot(i, threat);
            return i;
        }
    }
    return 0;
}

void CAIThreatEvaluation::InitializeSlot(int slot, const CAIThreat &threat) {
    slots[slot].used = 1;
    slots[slot].threat = threat;
    slots[slot].rank = 0;
    slots[slot].initialTime = 0.0f;
    slots[slot].reacted = 0;
    slots[slot].score = 0.0f;
}

static int CompareThreats(const void *a, const void *b) {
    float difference = ((const CAIThreatEvaluation::ThreatInfo *)a)->score - ((const CAIThreatEvaluation::ThreatInfo *)b)->score;
    if (difference < 0.0f)
        return -1;
    return difference > 0.0f;
}

void CAIThreatEvaluation::RankThreats() {
    qsort(slots, 15, sizeof(ThreatInfo), CompareThreats);
    int rank = 0;
    ThreatInfo *info = slots;
    for (int i = 0; i < 15; i++) {
        if (slots[i].used) {
            mostImportant = info;
            slots[i].rank = rank;
            rank++;
        }
        info++;
    }
}

float GetScoreStartByType(CAIThreat::ThreatType type) {
    float score = 0.0f;
    switch ((int)type) {
    case 7: return 1.0f;
    case 5: return 2.0f;
    case 4: return 3.0f;
    case 1: return 4.0f;
    case 3: return 5.0f;
    case 6: return 6.0f;
    case 2: break;
    }
    return score;
}

float GetScoreStartByType(CAIThreat::ThreatType);

static inline float ThreatDistance(const CVector3 &eye, const CAIThreatEvaluation::ThreatInfo &info) {
    return eye.DistanceSquared(info.threat.position);
}

void CAIThreatEvaluation::ScoreInitialThreat(int index) {
    const float maximum = 10000.0f;
    slots[index].score = GetScoreStartByType(slots[index].threat.type);
    if (!slots[index].threat.directed && !(slots[index].score <= 2.0f))
        slots[index].score = 2.0f;
    float distance = ThreatDistance(physics->position, slots[index]);
    if (!(distance <= maximum))
        distance = maximum;
    slots[index].score += distance * 0.0001f;
}

int GetReactionByType(CAIThreat::ThreatType type, EAIHighLevelState state) {
    int reaction = 0;
    switch ((int)type) {
    case 2:
        reaction = state == 2;
        break;
    case 4:
    case 5:
    case 7:
        reaction = 0;
        break;
    case 1:
    case 3:
    case 6:
        reaction = 1;
        break;
    }
    return reaction;
}

void CAIThreatEvaluation::ReactToThreat(ThreatInfo *info) {
    EAIHighLevelState state = aiObject->highLevelState;
    if (state == 2 || state == 3) {
        unsigned short event = GetReactionByType(info->threat.type, state) == 0 ? 456 : 457;
        BSObjectTriggerEvent(scriptObject, event, &info->threat, info->threat.source, true);
        info->reacted = 1;
    }
}

unsigned short NoiseTypeToEvent(int type) {
    int event = 48;
    switch (type) {
    case 48:
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 49:
        event = 49;
        break;
    }
    return event;
}

struct NoiseScriptData {
    unsigned char unknown00[0x10];
    int value10; // +0x10
    int value14; // +0x14
};
// The sound description on the stack. Only the default-constructed position and the ignored object
// are observed; the ignored object is compared without being written in this build.
struct NoiseInfo {
    void *source;       // +0x00
    CAIObject *ignored; // +0x04
    int type;           // +0x08
    int unknown0c;
    CVector3 position;  // +0x10
    unsigned char unknown20[0x20];
};
void MakeNoise(void *, CAIObject *filter, const CVector3 &position, int type, float loudness, bool, int) {
    NoiseInfo info;
    if (type == 48) {
        BSObject *script = (BSObject *)((ISceneNode *)g_scene.GetPlayer(0))->GetScriptObject();
        NoiseScriptData *data = (NoiseScriptData *)script->gameObject->GetScriptData();
        if (data->value10 && data->value14)
            return;
    }
    if (!(loudness >= 0.0f))
        loudness = 0.0f;
    if (!(loudness <= 6.0f))
        loudness = 6.0f;
    bool onNetwork = AIPathFinding::IsPointOnNetwork(position);
    for (CAIObject *other = CAIObject::GetGlobalListStart(); other; other = other->nextGlobal) {
        if (info.ignored != other && other->AsAISoldierObject()) {
            CAISoldierObject *soldier = other->AsAISoldierObject();
            if (soldier)
                soldier->threatEvaluation.PropagateSoundToMe(type, loudness, position, filter, onNetwork);
        }
    }
}

void MakeNoise(ISceneNode *node, int type, float loudness, int value) {
    CAIObject *filter = 0;
    if (node)
        filter = node->GetAIObject();
    CVector3 position;
    if (node)
        node->GetPosition(position);
    MakeNoise(node, filter, position, type, loudness, true, value);
}

unsigned short NoiseTypeToEvent(int);

static inline void Difference(CVector3 &v, const CVector3 &a, const CVector3 &b) {
    v.x = a.x - b.x;
    v.y = a.y - b.y;
    v.z = a.z - b.z;
}

static inline float MagnitudeSquared(const CVector3 &v) {
    float mag = v.x * v.x + v.y * v.y;
    mag += v.z * v.z;
    return mag;
}

void CAIThreatEvaluation::PropagateSoundToMe(int type, float volume, const CVector3 &source, CAIObject *object, bool directed) {
    float range = aiObject->GetHearingDistance() * volume;
    CVector3 separation;
    Difference(separation, physics->position, source);
    if (MagnitudeSquared(separation) >= range * range)
        return;
    CAIThreat::ThreatType kind;
    switch (type) {
    case 48:
        kind = (CAIThreat::ThreatType)2;
        break;
    case 1:
        kind = (CAIThreat::ThreatType)5;
        if (aiObject->IsValidTargetTeam(object->team))
            kind = (CAIThreat::ThreatType)6;
        break;
    case 2:
        kind = (CAIThreat::ThreatType)4;
        break;
    case 3:
        kind = (CAIThreat::ThreatType)3;
        break;
    case 4:
        kind = (CAIThreat::ThreatType)7;
        break;
    // This explicit selector survives as a compare even though it shares the default value.
    case 49:
        kind = (CAIThreat::ThreatType)1;
        break;
    default:
        kind = (CAIThreat::ThreatType)1;
        break;
    }
    static CAIThreat threat;
    threat = CAIThreat(kind, source, object ? object->scriptObject : 0, directed);
    BSRegisterTimerEvent(5, NoiseTypeToEvent(type), scriptObject, &threat, TIMER_KEEP_EARLIER);
    ((CAISoldierObject *)aiObject)->threatEvaluation.AddThreat(threat);
}

void CAIThreatEvaluation::ClearSlot(int slot) {
    if (slots[slot].used)
        count--;
    slots[slot].used = 0;
    slots[slot].score = 0.0f;
    slots[slot].reacted = 0;
    if (mostImportant == &slots[slot])
        mostImportant = 0;
}

void CAIThreatEvaluation::DebugDraw() {}
