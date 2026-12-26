// FEScript.cpp: scripts, their tracks and their pooled allocation.
// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "FEScript.h"
#include "FEHash.h"
#include <string.h>
#include "FEMinList.h"

// The first word of each FETrackType in an object's data.
extern const long FETrackOffsets[11] = {0, 4, 7, 10, 14, 17, 19, 21, 25, 29, 33};
FEMinList FEScript::NodePool;


void FEScript::Init() {
    name = 0;
    hash = 0;
    unknown_c = 0;
    unknown_14 = 0;
    unknown_18 = 0;
    trackCount = 0;
    tracks = 0;
}
FEScript::~FEScript() {
    if (tracks) delete[] tracks;
    int zero = 0;
    tracks = (FEKeyTrack *)zero;
    if (name) delete[] name;
    name = (char *)zero;
}

FEScript::FEScript(FEScript &other, bool reference) {
    Init(); SetName(other.name);
    unknown_c = other.unknown_c; time = other.time; unknown_14 = other.unknown_14;
    SetTrackCount(other.trackCount);
    if (reference) {
        for (unsigned long i = 0; i < (unsigned long)trackCount; ++i) {
            tracks[i].unknown_0 = other.tracks[i].unknown_0;
            tracks[i].valueSize = other.tracks[i].valueSize;
            tracks[i].unknown_2 = other.tracks[i].unknown_2;
            tracks[i].flags = other.tracks[i].flags;
            tracks[i].lastKeyTime = other.tracks[i].lastKeyTime;
            tracks[i].dataOffset = other.tracks[i].dataOffset;
            tracks[i].baseKey = other.tracks[i].baseKey;
            tracks[i].keys.ReferenceList(&other.tracks[i].keys);
        }
    } else {
        for (unsigned long i = 0; i < (unsigned long)trackCount; ++i) tracks[i] = other.tracks[i];
    }
    events = other.events;
}

typedef FEPoolNode<FEScript, 32> FEScriptPoolNode;

void *FEScript::operator new(unsigned int) {
    FEMinList &pool = NodePool;
    FEScriptPoolNode *node;
    for (node = (FEScriptPoolNode *)pool.head; node; node = (FEScriptPoolNode *)node->next) {
        if (node->freeList.count) break;
    }
    if (!node) {
        node = new ("source/FEngine/ObjectPool.h:87") FEScriptPoolNode;
        pool.AddNode(0, node);
    }
    FEScript *object = (FEScript *)node->freeList.RemHead();
    node->used++;
    object->Init();
    return object;
}
void FEScript::operator delete(void *p) {
    ((FEScript *)p)->~FEScript();
    FEMinList &pool = NodePool;
    for (FEScriptPoolNode *node = (FEScriptPoolNode *)pool.head; node; node = (FEScriptPoolNode *)node->next) {
        if (node->Contains(p)) {
            node->freeList.AddTail((FEScript *)p);
            if (--node->used == 0) {
                pool.RemNode(node);
                delete node;
            }
            return;
        }
    }
}
void FEScript::SetName(const char *text) {
    if (name) {
        delete[] name;
        name = 0;
    }
    hash = (unsigned long)-1;
    if (text) {
        name = new ("source/FEngine/FEScript.cpp:145") char[strlen(text) + 1];
        strcpy(name, text);
        hash = FEHashUpper(name);
    }
}
void FEScript::SetTrackCount(long count) {
    if (tracks) delete[] tracks;
    trackCount = count;
    tracks = 0;
    if (count) tracks = new ("source/FEngine/FEScript.cpp:159") FEKeyTrack[count];
}
FEKeyTrack *FEScript::FindTrack(FEKeyTrack_Indices index) const {
    long offset = FETrackOffsets[index];
    for (unsigned long i = 0; i < trackCount; i++) {
        if (tracks[i].dataOffset == offset) return &tracks[i];
    }
    return 0;
}

