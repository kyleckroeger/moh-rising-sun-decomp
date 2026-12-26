// FEObject.cpp: an object's construction, name, scripts and keyed data. See docs/Frontend.md and
// docs/research/feng-packages.md. Constants of functions the original linker dropped lie between SetPosition's and its
// neighbours', so the file stays in three parts: FEObjectPosition.cpp and FEObjectScript.cpp have the rest.
#include "FESlotPool.h"
#include "FEImage.h"
#include "FEColoredImage.h"
#include "FEImageData.h"
#include "FEngine.h"
#include "FEScript.h"
#include "FEMessageResponse.h"
#include "FEngInterpolation.h"
#include <string.h>

extern FEMultiPool ObjDataPool; // Private to the original file; FEObjectScript.cpp has it.

static bool Close(float a, float b, float tolerance) {
    bool close = false;
    if (!(a + tolerance < b)) close = a - tolerance <= b;
    return close;
}

// Inferred inline helpers.
static inline unsigned long NextGUID() { return FEngine::SysGUID++; }
static inline FEMinNode *Head(const FEMinList &list) { return list.head; }

FEObject::FEObject() : hash(0), name(0), flags(0), renderContext(0),
    resourceData(0), resourceHandle(0), data(0), dataSize(0) {
    guid = NextGUID();
}
FEObject::FEObject(const FEObject &other, bool referenceScripts)
    : hash(0), name(0), flags(0), resourceData(0), resourceHandle(0), data(0) {
    guid = NextGUID();
    SetDataSize(other.dataSize);
    memset(data, 0, dataSize);
    type = other.type; flags = other.flags;
    renderContext = other.renderContext; resourceIndex = other.resourceIndex;
    resourceData = other.resourceData;
    SetName(other.name);
    for (FEMessageResponse *node = (FEMessageResponse *)other.responseList.head; node;
         node = (FEMessageResponse *)node->next) {
        FEMessageResponse *copy = new FEMessageResponse;
        unsigned long count = node->count;
        copy->SetCount(count); copy->message = node->message;
        for (unsigned long i = 0; i < count; ++i) copy->responses[i] = node->responses[i];
        responseList.AddTail(copy);
    }
    FEScript *copy;
    for (FEScript *node = (FEScript *)Head(other.scriptList); node; node = (FEScript *)node->next) {
        copy = new FEScript(*node, referenceScripts);
        scriptList.AddTail(copy);
    }
    SetCurrentScript(FindScript(other.currentScript->hash));
    copy = (FEScript *)Head(scriptList);
    for (FEScript *node = (FEScript *)Head(other.scriptList); node; node = (FEScript *)node->next) {
        if (node->unknown_18) copy->unknown_18 = (unsigned long)FindScript(((FEScript *)node->unknown_18)->hash);
        copy = (FEScript *)copy->next;
    }
}

FEObject::~FEObject() {
    if (pDestructorCallback) pDestructorCallback->ObjectDestroyed(this);
    ObjDataPool.Free(data);
    if (name) delete[] name;
}

void FEObject::SetDataSize(unsigned long size) {
    ObjDataPool.Free(data);
    data = 0;
    data = ObjDataPool.Alloc(size);
    dataSize = size;
}

void FEObject::SetName(const char *text) {
    if (name) {
        delete[] name;
        name = 0;
    }
    hash = (unsigned long)-1;
    if (text) {
        name = new ("source/FEngine/FEObject.cpp:197") char[strlen(text) + 1];
        strcpy(name, text);
        hash = FEHashUpper(name);
    }
}

FEScript *FEObject::FindScript(unsigned long hash) const {
    FEScript *script = (FEScript *)scriptList.head;
    while (script && script->hash != hash) script = (FEScript *)script->next;
    return script;
}

// Inferred inline helpers.
static inline void Assign(FEVector2 &out, const FEVector2 &in) { out.x = in.x; out.y = in.y; }
static inline void Assign(FEVector3 &out, const FEVector3 &in) { out.x = in.x; out.y = in.y; out.z = in.z; }
static inline FEVector2 Subtract(const FEVector2 &a, const FEVector2 &b) { return FEVector2(a.x - b.x, a.y - b.y); }
static inline void Assign(FEQuaternion &out, const FEQuaternion &in) { out.x = in.x; out.y = in.y; out.z = in.z; out.w = in.w; }
static inline FEQuaternion ComposeKey(const FEQuaternion &a, const FEQuaternion &b) {
    FEQuaternion r;
    r.x = 0.0f;
    r.y = 0.0f;
    r.z = 0.0f;
    r.w = 1.0f;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    r.x += a.x * b.w + b.x * a.w;
    r.y += a.y * b.w + b.y * a.w;
    r.z += a.z * b.w + b.z * a.w;
    r.w = a.w * b.w - (a.x * b.x + a.y * b.y + a.z * b.z);
    return r;
}
static inline void Conjugate(FEQuaternion &q) { q.x = -q.x; q.y = -q.y; q.z = -q.z; }
void FEObject::SetupMoveToTracks() {
    unsigned long count = currentScript->trackCount;
    FEKeyTrack *tracks = currentScript->tracks;
    for (unsigned long i = 0; i < count; ++i) {
        FEKeyTrack *track = &tracks[i];
        track->flags &= 0x7f;
        if (track->unknown_2 == 3 || track->unknown_2 == 4) {
            FEKeyNode &from = track->baseKey;
            void *value = (unsigned long *)data + track->dataOffset;
            FEKeyNode *key = (FEKeyNode *)track->keys.GetHead();
            if (!key) continue;
            switch (track->unknown_0) {
            case 1: *(long *)&key->value = *(long *)value - *(long *)&from.value; break;
            case 2: *(float *)&key->value = *(float *)value - *(float *)&from.value; break;
            case 3: Assign(*(FEVector2 *)&key->value, Subtract(*(FEVector2 *)value, *(FEVector2 *)&from.value)); break;
            case 4: Assign(*(FEVector3 *)&key->value, *(FEVector3 *)value - *(FEVector3 *)&from.value); break;
            case 5: {
                FEQuaternion inverse = *(FEQuaternion *)&from.value;
                Conjugate(inverse);
                Assign(*(FEQuaternion *)&key->value, ComposeKey(*(FEQuaternion *)value, inverse));
                break;
            }
            case 6: {
                FEColor delta = *(FEColor *)value - *(FEColor *)&from.value;
                *(FEColor *)&key->value = delta;
                break;
            }
            }
        }
    }
}

void FEObject::SetCurrentScript(FEScript *script) {
    currentScript = script;
    if (script) SetupMoveToTracks();
}
FEMessageResponse *FEObject::FindResponse(unsigned long message) const {
    FEMessageResponse *response = (FEMessageResponse *)responseList.head;
    while (response && response->message != message) response = (FEMessageResponse *)response->next;
    return response;
}

// Inferred helper: the vector copies here are expanded in place, unlike FEVector3::operator=.
static inline void SetVector(FEVector3 &out, const FEVector3 &in) {
    out.x = in.x;
    out.y = in.y;
    out.z = in.z;
}
void FEObject::SetTrackValue(FEKeyTrack_Indices index, const FEVector3 &value, bool relative) {
    for (FEScript *script = (FEScript *)scriptList.head; script; script = (FEScript *)script->next) {
        FEKeyTrack *track = script->FindTrack(index);
        if (track) {
            if (relative) *(FEVector3 *)&track->baseKey.value += value;
            else SetVector(*(FEVector3 *)&track->baseKey.value, value);
            track->flags &= 0x7f;
        }
    }
    if (relative) *(FEVector3 *)(data + GetDataOffset(index)) += value;
    else SetVector(*(FEVector3 *)(data + GetDataOffset(index)), value);
}
