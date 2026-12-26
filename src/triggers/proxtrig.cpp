// AI-assisted reconstruction from GR8E69 proxtrig.cpp: which triggers and light volumes each object is in, and the messages
// for entering, leaving and using them. See docs/TriggerObject.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "CRC.h"
#include "Proximity.h"
#include "AIBot.h"
#include "BPD.h"
#include "CMatrix.h"
#include "CQuaternion.h"
#include "CameraShake.h"
#include "FlexPropDatabase.h"
#include "ObjCreate.h"
#include "SceneObjects.h"
#include "ScriptRuntime.h"
#include "ScriptTimers.h"
#include "TriggerObject.h"
#include "WorldObject.h"

extern _PropBSPNode *g_pPBSPHead;
extern unsigned int g_pNumTriggers;
int IsPointInFlexTrigger(const CVector3 &, FlexProp *);
int IsPointInLightVolume(const CVector3 &, const BPDLightVolume *);
int IsPointInTrigger(const CVector3 &, const MOH_core_Struct *);

static int g_PopUpMsgTimer = 0;
static inline int Moving(const CStaticObject *object) {
    const CStaticObject::Flags &flags = object->flags;
    int moving = 0;
    if (flags.scriptMoving)
        moving = 1;
    else if (flags.scriptRotating)
        moving = 1;
    else if (flags.motionPlaying)
        moving = 1;
    return moving;
}
void UpdateProximityTriggerStatus() {
    int first = 0;
    if (g_PopUpMsgTimer > 0)
        --g_PopUpMsgTimer;
    bool hasPlayers = first < g_scene.playerCount;
    int i = first;
    if (hasPlayers) {
        do {
            CPlayerObject *player = g_scene.GetPlayer(i);
            if (player && player->flags.triggerChecks)
                UpdateProximityTriggerState((BSGO_Basic *)((char *)player + 0x10e0), false, false, false);
            ++i;
        } while (i < g_scene.playerCount);
    }
    for (BSGO_Basic *p = (BSGO_Basic *)g_pGermanList; p; p = p->next)
        UpdateProximityTriggerState(p, true, false, false);
    for (BSGO_Basic *p = (BSGO_Basic *)g_pAnimatedMechList; p; p = p->next)
        UpdateProximityTriggerState(p, true, true, false);
    for (BSGO_Basic *p = (BSGO_Basic *)g_pBoxList; p; p = p->next) {
        CStaticObject *object = p->GetSceneNode()->AsStaticObject();
        if (object && Moving(object))
            UpdateProximityTriggerState(p, true, object->flags.motionRelative, false);
    }
    for (BSGO_Basic *p = (BSGO_Basic *)g_pTankList; p; p = p->next) {
        CHierObject *object = p->GetSceneNode()->AsHierObject();
        if (object && Moving(object))
            UpdateProximityTriggerState(p, true, false, false);
    }
}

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

void TriggerEnterAndLeaveMessages(BSGO_Basic *object, bool other) {
    _ProximityData *data = (_ProximityData *)object->GetProximityData();
    if (data->leaf == data->priorLeaf || !data->priorLeaf) {
        unsigned int changed = data->current ^ data->prior;
        unsigned int entered = changed & data->current;
        unsigned int left = changed & data->prior;
        for (int i = 0; entered; ++i, entered >>= 1)
            if (entered & 1)
                TriggerEnterMessages(object, data->leaf->indices[i], other);
        for (int i = 0; left; ++i, left >>= 1)
            if (left & 1)
                TriggerLeaveMessages(object, data->leaf->indices[i], other);
    } else {
        unsigned short *a = data->leaf->indices;
        unsigned short *endA = a + data->leaf->count;
        unsigned short *b = data->priorLeaf->indices;
        unsigned short *endB = b + data->priorLeaf->count;
        unsigned int current = data->current;
        unsigned int prior = data->prior;
        unsigned int maskA = 1, maskB = 1;
        while (a != endA && b != endB) {
            if (*a < *b) {
                if (maskA & current)
                    TriggerEnterMessages(object, *a, other);
                ++a;
                maskA <<= 1;
            } else if (*a > *b) {
                if (maskB & prior)
                    TriggerLeaveMessages(object, *b, other);
                ++b;
                maskB <<= 1;
            } else {
                unsigned int here = maskA & current;
                unsigned int there = maskB & prior;
                if (here && !there)
                    TriggerEnterMessages(object, *a, other);
                else if (there && !here)
                    TriggerLeaveMessages(object, *b, other);
                ++a;
                maskA <<= 1;
                ++b;
                maskB <<= 1;
            }
        }
        while (a != endA) {
            if (current & maskA)
                TriggerEnterMessages(object, *a, other);
            ++a;
            maskA <<= 1;
        }
        while (b != endB) {
            if (prior & maskB)
                TriggerLeaveMessages(object, *b, other);
            ++b;
            maskB <<= 1;
        }
    }
}

void TriggerEnterMessages(BSGO_Basic *object, unsigned short id, bool other) {
    int scripted = (id & 0xc000) == 0x4000;
    int light = (id & 0xc000) == 0x8000;
    id &= 0x3fff;
    unsigned int count = 0;
    unsigned long *messages = 0;
    if (light) {
        IMovingSceneNode *node = object->GetSceneNode()->AsMovingNode();
        if (node)
            node->EnterLightVolume(&g_pLightVolumes[id]);
    } else if (scripted) {
        unsigned short event;
        if (other) {
            event = 260;
            if (g_bInMultiplayerMode) {
                CBotObject *bot = object->GetSceneNode()->AsBotObject();
                if (bot)
                    bot->CheckTrigger();
            }
        } else {
            event = 262;
            g_pTriggeringPlayer = object->GetSceneNode()->AsPlayerObject();
        }
        BSObjectTriggerEvent(g_pTriggerObjects[id].scriptObject, event, 0, object->script, true);
    } else {
        xyzProperty_Struct *property = g_pTriggerObjects[id].properties.legacy;
        if (property->field0c) {
            MOH_core_Struct *core = (MOH_core_Struct *)property;
            if (other) {
                if (core->field60) {
                    count = *core->field60;
                    messages = core->field60 + 1;
                }
            } else if (core->field58) {
                count = *core->field58;
                messages = core->field58 + 1;
            }
            for (unsigned int i = 0; i < count; ++i) {
                BSSendMessage((unsigned short)*messages, g_pTriggerObjects[id].scriptObject,
                              &g_pTriggerObjects[id], object->script, 0);
                ++messages;
            }
            TriggerSpecialCaseEnter(object, id, other);
        } else
            UniquePropertyEnterHandler(&g_pTriggerObjects[id], object, other);
    }
}

void TriggerLeaveMessages(BSGO_Basic *object, unsigned short id, bool other) {
    int scripted = (id & 0xc000) == 0x4000;
    int light = (id & 0xc000) == 0x8000;
    id &= 0x3fff;
    unsigned int count = 0;
    unsigned long *messages = 0;
    if (light) {
        IMovingSceneNode *node = object->GetSceneNode()->AsMovingNode();
        if (node)
            node->ExitLightVolume(&g_pLightVolumes[id]);
    } else if (scripted) {
        unsigned short event = other ? 261 : 263;
        BSObjectTriggerEvent(g_pTriggerObjects[id].scriptObject, event, 0, object->script, true);
    } else {
        xyzProperty_Struct *property = g_pTriggerObjects[id].properties.legacy;
        if (property->field0c) {
            MOH_core_Struct *core = (MOH_core_Struct *)property;
            if (other) {
                if (core->field64) {
                    count = *core->field64;
                    messages = core->field64 + 1;
                }
            } else if (core->field5c) {
                count = *core->field5c;
                messages = core->field5c + 1;
            }
            for (unsigned int i = 0; i < count; ++i) {
                BSSendMessage((unsigned short)*messages, g_pTriggerObjects[id].scriptObject,
                              &g_pTriggerObjects[id], object->script, 0);
                ++messages;
            }
            TriggerSpecialCaseExit(object, id, other);
        }
    }
}

void TriggerActivateMessages(BSGO_Basic *object, bool other) {
    _ProximityData *data = (_ProximityData *)object->GetProximityData();
    unsigned short *it = data->leaf->indices;
    unsigned short *end = it + data->leaf->count;
    unsigned int current = data->current;
    unsigned int mask = 1;
    while (it != end) {
        if (current & mask)
            TriggerActivateMessageList(object, *it, other);
        ++it;
        mask <<= 1;
    }
}

void TriggerActivateMessageList(BSGO_Basic *object, unsigned short id, bool other) {
    int scripted = (id & 0xc000) == 0x4000;
    int light = (id & 0xc000) == 0x8000;
    id &= 0x3fff;
    unsigned int count = 0;
    unsigned long *messages = 0;
    if (scripted) {
        g_pTriggeringPlayer = object->GetSceneNode()->AsPlayerObject();
        BSObjectTriggerEvent(g_pTriggerObjects[id].scriptObject, 264, 0, object->script, true);
    } else if (!light) {
        xyzProperty_Struct *property = g_pTriggerObjects[id].properties.legacy;
        if (property->field0c) {
            MOH_core_Struct *core = (MOH_core_Struct *)property;
            if (other) {
                if (core->field6c) {
                    count = *core->field6c;
                    messages = core->field6c + 1;
                }
            } else if (core->field68) {
                count = *core->field68;
                messages = core->field68 + 1;
            }
            for (unsigned int i = 0; i < count; ++i) {
                BSSendMessage((unsigned short)*messages, g_pTriggerObjects[id].scriptObject,
                              &g_pTriggerObjects[id], object->script, 0);
                ++messages;
            }
        }
    }
}

// As in LoadCompartment, the native call clears the variadic flag.
struct CompartmentProperty {
    xyzProperty_Struct base;
    unsigned char unknown2c[8];
    short indices[4];
};
void UniquePropertyEnterHandler(TriggerObject *trigger, BSGO_Basic *, bool other) {
    if (trigger->properties.legacy->field00 == 0x4d078f23 && !other) {
        CWorldObject::SAcquireSet request, copy;
        CWorldObject::SAcquireSet set = {0};
        CompartmentProperty *data = (CompartmentProperty *)trigger->properties.legacy;
        set.compartments[0] = data->indices[0];
        set.compartments[1] = data->indices[1];
        set.compartments[2] = data->indices[2];
        set.compartments[3] = data->indices[3];
        copy = set;
        request = copy;
        g_scene.world->Acquire(request, true, false);
    }
}

int IsPointInTrigger(const CVector3 &point, TriggerObject &trigger) { return IsPointInFlexTrigger(point, &trigger.properties.flex); }

static inline void Difference(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}
static inline float Projection(const CVector3 &axis, const CVector3 &delta) {
    float distance = axis.x * delta.x;
    distance += axis.y * delta.y;
    distance += axis.z * delta.z;
    return distance;
}
static inline float HalfExtent(float value) {
    float extent = -value;
    if (!(extent >= value))
        extent = value;
    return extent;
}
static inline int InsideBox(const CVector3 &point, const CMatrix &matrix,
                            float width, float depth, float height) {
    width = HalfExtent(width);
    depth = HalfExtent(depth);
    height = HalfExtent(height);
    CVector3 center, delta, local;
    center = matrix.GetPos();
    Difference(delta, point, center);
    local.Set(Projection(matrix.GetRight(), delta),
              Projection(matrix.GetFront(), delta),
              Projection(matrix.GetUp(), delta));
    if (local.x > width || local.x < -width || local.y > depth || local.y < -depth ||
        local.z > height || local.z < -height)
        return 0;
    return 1;
}
int IsPointInTrigger(const CVector3 &point, const MOH_core_Struct *data) {
    const xyzProperty_Struct *property = (const xyzProperty_Struct *)data;
    CVector3 center;
    center.Set(property->field10, property->field14, property->field18);
    switch (data->field2c) {
    case 0: {
        float radius = data->field2e * 0.0625f;
        CVector3 delta;
        Difference(delta, point, center);
        return delta.LengthSquared() <= radius * radius;
    }
    case 1: {
        float radius = data->field2e * 0.0625f;
        float bottom = data->field32 * 0.0625f;
        float top = data->field30 * 0.0625f;
        CVector3 delta;
        Difference(delta, point, center);
        if (delta.LengthSquaredXY() > radius * radius)
            return 0;
        int inside = 0;
        if (!(delta.z > top))
            inside = delta.z >= bottom;
        return inside;
    }
    case 2: {
        CMatrix matrix;
        CMatrix *m = &matrix;
        ((const CQuaternion *)&property->field1c)->GetMatrix(*m);
        CVector3 position;
        position.Set(property->field10, property->field14, property->field18);
        m->SetPos(position);
        float x = data->field2e * 0.0625f;
        // This path deliberately reads +0x32 before +0x30.
        float y = data->field32 * 0.0625f;
        float z = data->field30 * 0.0625f;
        return InsideBox(point, *m, x, y, z);
    }
    }
    return 0;
}

int IsPointInFlexTrigger(const CVector3 &point, FlexProp *prop) {
    static int volume_type_offset = prop->GetFieldOffset(GetStringCRC("VolumeType"));
    static int radius_offset = prop->GetFieldOffset(GetStringCRC("Radius"));
    static int cylinder_bottom_offset = prop->GetFieldOffset(GetStringCRC("CylinderBottom"));
    static int cylinder_top_offset = prop->GetFieldOffset(GetStringCRC("CylinderTop"));
    static int box_x_offset = prop->GetFieldOffset(GetStringCRC("BoxX"));
    static int box_y_offset = prop->GetFieldOffset(GetStringCRC("BoxY"));
    static int box_z_offset = prop->GetFieldOffset(GetStringCRC("BoxZ"));
    int type = *(int *)prop->GetData(volume_type_offset);
    CVector3 center;
    prop->GetPosition(center);
    if (type == 0) {
        float radius = *(float *)prop->GetData(radius_offset);
        CVector3 delta;
        Difference(delta, point, center);
        return delta.LengthSquared() <= radius * radius;
    }
    if (type == 1) {
        float radius = *(float *)prop->GetData(radius_offset);
        float bottom = *(float *)prop->GetData(cylinder_bottom_offset);
        float top = *(float *)prop->GetData(cylinder_top_offset);
        CVector3 delta;
        Difference(delta, point, center);
        if (delta.LengthSquaredXY() > radius * radius)
            return 0;
        int inside = 0;
        if (!(delta.z > top))
            inside = delta.z >= bottom;
        return inside;
    }
    if (type == 2) {
        CMatrix matrix;
        CMatrix *m = &matrix;
        prop->GetMatrix(*m);
        float x = *(float *)prop->GetData(box_x_offset);
        float y = *(float *)prop->GetData(box_y_offset);
        float z = *(float *)prop->GetData(box_z_offset);
        return InsideBox(point, *m, x, y, z);
    }
    return 0;
}

int IsPointInLightVolume(const CVector3 &point, const BPDLightVolume *volume) {
    const float *position = Vector3Components(point);
    const PropPlane4 *plane = volume->planes;
    for (int i = 0; i < volume->planeCount; ++i, ++plane) {
        float distance = plane->x * position[0] + plane->y * position[1]
                       + plane->z * position[2] + plane->d;
        if (!(distance >= 0.0f))
            return 0;
    }
    return 1;
}

void TriggerSpecialCaseEnter(BSGO_Basic *object, unsigned short id, bool) {
    TriggerObject *trigger = &g_pTriggerObjects[id];
    xyzProperty_Struct *data = trigger->properties.legacy;
    if (data->field0c == 5 && ((MOH_core_Struct *)data)->field48 == 0x2070a66d)
        ((CPlayerObject *)object->GetSceneNode())->SetClimbingState(true);
}

void TriggerSpecialCaseExit(BSGO_Basic *object, unsigned short id, bool) {
    TriggerObject *trigger = &g_pTriggerObjects[id];
    xyzProperty_Struct *data = trigger->properties.legacy;
    if (data->field0c == 5 && ((MOH_core_Struct *)data)->field48 == 0x2070a66d)
        ((CPlayerObject *)object->GetSceneNode())->SetClimbingState(false);
}
