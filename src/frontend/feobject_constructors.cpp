// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#include "FEngine.h"
#include "FEScript.h"
#include "FEMessageResponse.h"
#include <string.h>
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
