// FEObject.cpp: an object's construction, name, scripts and keyed data. See docs/Frontend.md and
// docs/research/feng-packages.md.
#include "FESlotPool.h"
#include "FEImage.h"
#include "FEColoredImage.h"
#include "FEImageData.h"
#include "FEngine.h"
#include "FEScript.h"
#include "FEMessageResponse.h"
#include "FEngInterpolation.h"
#include <string.h>

FEObjectDestructorCallback *FEObject::pDestructorCallback = 0;
static FEMultiPool ObjDataPool;
// Data for the object type with the most of it.
static FEColoredImageData MaximumObjData;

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

// Inferred helper: sets the components in x, y, z order; the FEVector3 constructor stores them the other way round.
static inline void SetVector(FEVector3 &out, float x, float y, float z) {
    out.x = x;
    out.y = y;
    out.z = z;
}
// Inferred helper: true when all three components agree within the tolerance.
static inline bool Same(const FEVector3 &a, const FEVector3 &b) {
    if (!(Close(a.x, b.x, 0.000001f) && Close(a.y, b.y, 0.000001f))) return false;
    return Close(a.z, b.z, 0.000001f);
}
// Stand-in for a function the original linker dropped: the pool holds this 0 and 0.000001 before SetPosition's own, and
// again after them. SetPivot and SetSize, which would test their vectors the same way, are guesses.
void RemovedSetPivot(FEObject *object, const FEVector3 &value) {
    FEVector3 zero;
    SetVector(zero, 0.0f, 0.0f, 0.0f);
    if (!Same(value, zero)) object->flags |= 0x400000;
}
void FEObject::SetPosition(const FEVector3 &value, bool relative) {
    if (type > 255) return;
    if (relative) {
        FEVector3 zero;
        SetVector(zero, 0.0f, 0.0f, 0.0f);
        if (Same(value, zero) != true) flags |= 0x400000;
    } else if (!Same(value, ((FEObjData *)data)->position)) flags |= 0x400000;
    SetTrackValue((FEKeyTrack_Indices)2, value, relative);
}
// The second one; see RemovedSetPivot.
void RemovedSetSize(FEObject *object, const FEVector3 &value) {
    FEVector3 zero;
    SetVector(zero, 0.0f, 0.0f, 0.0f);
    if (!Same(value, zero)) object->flags |= 0x400000;
}
void FEObject::SetScript(unsigned long hash, bool restart) { SetScript(FindScript(hash), restart); }
void FEObject::SetScript(FEScript *script, bool restart) {
    if (restart || script != currentScript) {
        SetCurrentScript(script);
        currentScript->time = 0;
    }
}

long FEObject::GetDataOffset(FEKeyTrack_Indices index) {
    switch (index) {
    case 0: return 0;
    case 1: return 16;
    case 2: return 28;
    case 3: return 40;
    case 4: return 56;
    case 5: return 68;
    case 6: return 76;
    case 7: return 84;
    case 8: return 100;
    case 9: return 116;
    case 10: return 132;
    }
    return 0;
}
FEObject *FEObject::Clone(bool deep) {
    return new ("source/FEngine/FEObject.cpp:633") FEObject(*this, deep);
}
