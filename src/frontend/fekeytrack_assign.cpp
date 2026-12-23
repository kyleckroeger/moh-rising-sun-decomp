// AI-assisted reconstruction from GR8E69; see docs/research/feng-animation-lists.md.
#include "FEScript.h"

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
