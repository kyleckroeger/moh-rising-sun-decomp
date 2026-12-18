// AI-assisted reconstruction from GR8E69. See docs/TriggerObject.md.
#include "Proximity.h"
#include "ScriptTimers.h"
#include "AIBot.h"
#include "WorldObject.h"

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
extern "C" void *memset(void *, int, ...);

struct CompartmentProperty {
    xyzProperty_Struct base;
    unsigned char unknown2c[8];
    short indices[4];
};

void UniquePropertyEnterHandler(TriggerObject *trigger, BSGO_Basic *, bool other) {
    if (trigger->properties.legacy->field00 == 0x4d078f23 && !other) {
        CWorldObject::SAcquireSet request, copy, set;
        memset(&set, 0, sizeof(set));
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
