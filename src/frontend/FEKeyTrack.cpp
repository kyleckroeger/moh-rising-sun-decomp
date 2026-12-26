// AI-assisted reconstruction from GR8E69; see docs/research/feng-animation-lists.md.
// FEKeyTrack's keys and their pooled allocation.
// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "FEScript.h"
#include "FEColor.h"
#include "FEMinList.h"

FEMinList FEKeyNode::NodePool;

// Inferred inline helpers.
static inline void AddTail(FERefList &list, FEMinNode *node) { list.AddNode(list.tail, node); }
static inline void Purge(FERefList &list) {
    FEMinNode *old;
    while ((old = list.RemHead())) delete old;
}

void FEKeyTrack::operator=(FEKeyTrack &source) {
    Purge(keys);
    unknown_0 = source.unknown_0;
    valueSize = source.valueSize;
    unknown_2 = source.unknown_2;
    flags = source.flags;
    lastKeyTime = source.lastKeyTime;
    dataOffset = source.dataOffset;
    baseKey.time = source.baseKey.time;
    baseKey.value = source.baseKey.value;
    FERefList &from = source.keys;
    if (from.isReference) {
        keys.ReferenceList((FERefList *)from.head);
    } else {
        for (FEKeyNode *node = (FEKeyNode *)from.head; node; node = (FEKeyNode *)node->next) {
            FEKeyNode *copy = new FEKeyNode;
            copy->time = node->time;
            copy->value = node->value;
            AddTail(keys, copy);
        }
    }
}

typedef FEPoolNode<FEKeyNode, 256> FEKeyNodePoolNode;

void *FEKeyNode::operator new(unsigned int) {
    FEMinList &pool = NodePool;
    FEKeyNodePoolNode *node;
    for (node = (FEKeyNodePoolNode *)pool.head; node; node = (FEKeyNodePoolNode *)node->next) {
        if (node->freeList.count) break;
    }
    if (!node) {
        node = new ("source/FEngine/ObjectPool.h:87") FEKeyNodePoolNode;
        pool.AddNode(0, node);
    }
    FEKeyNode *object = (FEKeyNode *)node->freeList.RemHead();
    node->used++;
    return object;
}
void FEKeyNode::operator delete(void *p) {
    ((FEKeyNode *)p)->~FEKeyNode();
    FEMinList &pool = NodePool;
    for (FEKeyNodePoolNode *node = (FEKeyNodePoolNode *)pool.head; node; node = (FEKeyNodePoolNode *)node->next) {
        if (node->Contains(p)) {
            node->freeList.AddTail((FEKeyNode *)p);
            if (--node->used == 0) {
                pool.RemNode(node);
                delete node;
            }
            return;
        }
    }
}

FEKeyNode *FEKeyTrack::GetKeyAt(long time) {
    FEKeyNode *key;
    if (time < 0 || !(key = (FEKeyNode *)keys.GetHead())) return &baseKey;
    while (key->next) {
        if (key->time >= time) break;
        key = (FEKeyNode *)key->next;
    }
    return key;
}

FEKeyNode *FEKeyTrack::GetDeltaKeyAt(long time) {
    FEKeyNode *key = (FEKeyNode *)keys.GetHead();
    if (!key) return 0;
    while (key->next) {
        if (key->time >= time) break;
        key = (FEKeyNode *)key->next;
    }
    return key;
}

void FEKeyTrack::InsertKey(FEKeyNode *key) {
    FEKeyNode *after = (FEKeyNode *)keys.GetHead();
    if (after) {
        if (key->time < after->time) {
            keys.AddNode(0, key);
            return;
        }
        while (after) {
            if (!after->next || ((FEKeyNode *)after->next)->time > key->time) break;
            after = (FEKeyNode *)after->next;
        }
    }
    keys.AddNode(after, key);
}

FEKeyNode *FEKeyTrack::CreateKeyAt(long time) {
    FEKeyNode *key;
    for (key = (FEKeyNode *)keys.GetHead(); key; key = (FEKeyNode *)key->next) {
        if (key->time >= time) break;
    }
    if (!key || key->time != time) {
        key = new FEKeyNode;
        key->time = time;
        InsertKey(key);
    }
    return key;
}

// Inferred helper: both vector copies here are expanded in place, unlike FEVector3::operator=.
static inline void SetVector(FEVector3 &out, const FEVector3 &in) {
    out.x = in.x;
    out.y = in.y;
    out.z = in.z;
}

bool FEKeyTrack::SetKeyValueAt(long time, FEVector3 &value) {
    bool created = false;
    if (time == -1) {
        SetVector(*(FEVector3 *)&baseKey.value, value);
    } else {
        FEKeyNode *key = GetKeyAt(time);
        if (key->time != time) {
            key = CreateKeyAt(time);
            created = true;
        }
        FEVector3 delta = value - *(FEVector3 *)&baseKey.value;
        SetVector(*(FEVector3 *)&key->value, delta);
    }
    flags &= 0x7f;
    return created;
}

bool FEKeyTrack::SetKeyValueAt(long time, FEColor &value) {
    bool created = false;
    if (time == -1) {
        *(FEColor *)&baseKey.value = value;
    } else {
        FEKeyNode *key = GetKeyAt(time);
        if (key->time != time) {
            key = CreateKeyAt(time);
            created = true;
        }
        FEColor delta = value - *(FEColor *)&baseKey.value;
        *(FEColor *)&key->value = delta;
    }
    flags &= 0x7f;
    return created;
}

