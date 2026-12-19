// AI-assisted reconstruction from GR8E69. See docs/TriggerObject.md.
#include "Proximity.h"
#include "ScriptRuntime.h"
#include "FlexPropDatabase.h"

void ForceUpdateProximityTriggerStatus(BSGO_Basic *object, bool lightsOnly) {
    UpdateProximityTriggerState(object, true, false, lightsOnly);
}

static inline int WithinLeaf(const _PropBSPLeaf *leaf, const CVector3 &position) {
    int inside = 0;
    if (leaf && !(position.x > leaf->maxX) && !(position.x < leaf->minX) &&
        !(position.y > leaf->maxY))
        inside = position.y >= leaf->minY;
    return inside;
}

unsigned int UpdateProximityTriggerState(BSGO_Basic *object, bool other, bool skipFlex, bool lightsOnly) {
    _ProximityData *data = (_ProximityData *)object->GetProximityData();
    if (!data || (object->script && object->script->queueIdentity == ~0U))
        return 0;
    ISceneNode *node = object->GetSceneNode();
    CVector3 position;
    node->GetPosition(position);
    unsigned int count;
    if (WithinLeaf(data->leaf, position)) {
        count = CheckLeafsTriggers(data->leaf, position, data, other, skipFlex, lightsOnly);
        TriggerEnterAndLeaveMessages(object, other);
    } else {
        count = CheckFullTree(position, data, other, skipFlex, lightsOnly);
        TriggerEnterAndLeaveMessages(object, other);
    }
    return count;
}

// The walk begins on Y and changes axis at every internal node.
extern _PropBSPNode *g_pPBSPHead;

unsigned int CheckFullTree(CVector3 &point, _ProximityData *data, bool other, bool skipFlex, bool lightsOnly) {
    const _PropBSPNode *node = g_pPBSPHead;
    bool yAxis = true;
    float y = point.y, x = point.x;
    for (;;) {
        bool upper = yAxis ? y > node->split : x > node->split;
        if (upper) {
            if (node->upperIsLeaf)
                return CheckLeafsTriggers((const _PropBSPLeaf *)node->upper, point, data, other, skipFlex, lightsOnly);
            node = (const _PropBSPNode *)node->upper;
        } else {
            if (node->lowerIsLeaf)
                return CheckLeafsTriggers((const _PropBSPLeaf *)node->lower, point, data, other, skipFlex, lightsOnly);
            node = (const _PropBSPNode *)node->lower;
        }
        yAxis = !yAxis;
    }
}

extern unsigned int g_pNumTriggers;
int IsPointInLightVolume(const CVector3 &, const BPDLightVolume *);
int IsPointInTrigger(const CVector3 &, const MOH_core_Struct *);
int IsPointInFlexTrigger(const CVector3 &, FlexProp *);

unsigned int CheckLeafsTriggers(const _PropBSPLeaf *leaf, const CVector3 &point, _ProximityData *data,
                               bool other, bool skipFlex, bool lightsOnly) {
    unsigned int current = 0;
    unsigned int mask = 1;
    for (unsigned int i = 0; i < leaf->count; ++i, mask <<= 1) {
        unsigned short id = leaf->indices[i];
        int scripted = (id & 0xc000) == 0x4000;
        int light = (id & 0xc000) == 0x8000;
        id &= 0x3fff;
        if (light) {
            if (IsPointInLightVolume(point, &g_pLightVolumes[id]))
                current |= mask;
        } else if (!lightsOnly) {
            if (scripted) {
                if (!skipFlex) {
                    FlexProp prop;
                    int first = g_pNumTriggers - FlexPropDatabase::GetNumProperties();
                    FlexPropDatabase::GetPropertyByIndex(id - first, prop);
                    if (IsPointInFlexTrigger(point, &prop))
                        current |= mask;
                }
            } else {
                if (other) {
                    TriggerObject *trigger = &g_pTriggerObjects[id];
                    xyzProperty_Struct *property = trigger->properties.legacy;
                    MOH_core_Struct *core = (MOH_core_Struct *)property;
                    if (property->field0c && (core->field60 || core->field64 || core->field6c)) {
                        if (IsPointInTrigger(point, (MOH_core_Struct *)trigger->properties.legacy))
                            current |= mask;
                    }
                } else {
                    TriggerObject *trigger = &g_pTriggerObjects[id];
                    xyzProperty_Struct *property = trigger->properties.legacy;
                    MOH_core_Struct *core = (MOH_core_Struct *)property;
                    if (!property->field0c || core->field58 || core->field5c || core->field68) {
                        if (IsPointInTrigger(point, (MOH_core_Struct *)trigger->properties.legacy))
                            current |= mask;
                    } else if (property->field0c == 5 && core->field48 == 0x2070a66d) {
                        if (IsPointInTrigger(point, core))
                            current |= mask;
                    }
                }
            }
        }
    }
    data->prior = data->current;
    data->current = current;
    data->priorLeaf = data->leaf;
    data->leaf = leaf;
    return leaf->count;
}
