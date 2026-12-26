// FEPackage.cpp: a package's objects, scripts and resources. See docs/research/feng-lifecycle.md and
// docs/research/feng-packages.md.
#include "FEImage.h"
#include "FEGroup.h"
#include "FEString.h"
#include "FEListBox.h"
#include "FEMovie.h"
#include "FECodeListBox.h"
#include "FEPackage.h"
#include "FEngine.h"
#include "ShellManager.h"
#include "FEScript.h"
#include "FEMessageResponse.h"
#include "FEngInterpolation.h"
#include <string.h>

// The dirty flags UpdateObject must leave set: all of them until the engine has rendered since the last update.
unsigned long FEPackage::uHoldDirtyFlags = 0xffffffff;

int PackageInitStateCB::Callback(FEObject *object) {
    object->SetCurrentScript(object->FindScript(0x1744b3));
    object->currentScript->time = 0;
    object->flags |= 0x03c00000;
    return 1;
}

// The pending list destructor observes a separately owned string at +0x10.
struct FEPendingNodeView : FEMinNode { unsigned long unknown_c; char *text; };
FEPackage::FEPackage() {
    controlMask = 255;
    executing = 0;
    unknown_18 = 0;
    unknown_1c = 0;
    unknown_20 = 0;
    priority = 0;
    fileName = 0;
    parent = 0;
    unknown_40 = 0;
    resourceCount = 0;
    resourceRequests = 0;
    messageTargetCount = 0;
    messageTargets = 0;
    currentButton = 0;
    resourceNames = 0;
    libraryRefCount = 0;
    libraryRefs = 0;
    groupId = -1;
}
FEPackage::~FEPackage() {
    if (fileName) delete[] fileName;
    if (resourceRequests) delete[] resourceRequests;
    if (messageTargets) delete[] messageTargets;
    if (resourceNames) delete[] resourceNames;
    for (FEPendingNodeView *node = (FEPendingNodeView *)pendingList.RemHead(); node;
         node = (FEPendingNodeView *)pendingList.RemHead()) {
        if (node->text) delete[] node->text;
        delete node;
    }
    if (libraryRefs) delete[] libraryRefs;
}

void FEPackage::SetFilename(const char *name) {
    if (fileName) delete[] fileName;
    fileName = 0;
    if (name) {
        fileName = new ("source/FEngine/FEPackage.cpp:100") char[strlen(name) + 1];
        strcpy(fileName, name);
    }
}
int FEPackage::Startup(FEGameInterface *game) {
    int result = 1;
    if (!game->LoadResources(this, resourceCount, resourceRequests)) result = 0;
    ConnectObjectResources();
    return result;
}
void FEPackage::Shutdown(FEGameInterface *game) {
    if (game) game->UnloadResources(this, resourceCount, resourceRequests);
}
FEMessageResponse *FEPackage::FindResponse(unsigned long message) {
    FEMessageResponse *response = (FEMessageResponse *)responseList.head;
    while (response && response->message != message) response = (FEMessageResponse *)response->next;
    return response;
}
int FEPackage::ForAllChildren(FEGroup *group, FEObjectCallback &callback) {
    for (FEObject *object = (FEObject *)group->childList.head; object; object = (FEObject *)object->next) {
        if (!callback.Callback(object)) return 0;
        if (object->type == 5 && !ForAllChildren((FEGroup *)object, callback)) return 0;
    }
    return 1;
}
int FEPackage::ForAllObjects(FEObjectCallback &callback) {
    for (FEObject *object = (FEObject *)objectList.head; object; object = (FEObject *)object->next) {
        if (!callback.Callback(object)) return 0;
        if (object->type == 5 && !ForAllChildren((FEGroup *)object, callback)) return 0;
    }
    return 1;
}
FEObject *FEPackage::FindObjectByName(const char *name) { return FindObjectByHash(FEHashUpper(name)); }
FEObject *FEPackage::FindObjectByHash(unsigned long hash) {
    FEFindByHash find;
    find.hash = hash;
    find.found = 0;
    ForAllObjects(find);
    return find.found;
}
FEObject *FEPackage::FindObjectByGUID(unsigned long guid) {
    FEFindByGUID find;
    find.guid = guid;
    find.found = 0;
    ForAllObjects(find);
    return find.found;
}

void FEPackage::IssueScriptMessages(FEngine *engine, FEObject *object, FEScript *script,
                                   long start, long end) {
    FEEvent *events = script->events.events;
    long count = script->events.count;
    if (end < start) return;
    if ((unsigned long)end == script->unknown_c) ++end;
    long i = 0;
    while (i < count && events[i].time < (unsigned long)start) ++i;
    for (; i < count && events[i].time < (unsigned long)end; ++i) {
        FEEvent &event = events[i];
        switch (event.target) {
        case 0:
            if (event.message == 0x1b3909aa) SetCurrentButton(engine, FindObjectByGUID(event.target), true);
            else engine->QueueMessage(event.message, object, this, 0, 0);
            break;
        case 0xffffffff:
            engine->SendMessageToGame(event.message, object, this, 0);
            break;
        case 0xfffffffc:
            engine->QueueMessage(event.message, object, this, (FEObject *)-4, 0);
            break;
        case 0xfffffffb:
            engine->QueueMessage(event.message, object, this, (FEObject *)-5, 0);
            break;
        case 0xfffffffa:
            engine->QueueMessage(event.message, object, this, (FEObject *)-6, 0);
            break;
        default: {
            FEObject *target = FindObjectByGUID(event.target);
            if (event.message == 0x1b3909aa) SetCurrentButton(engine, FindObjectByGUID(event.target), true);
            else if (object) engine->QueueMessage(event.message, object, this, target, 0);
            break;
        }
        }
    }
}

void FEPackage::UpdateGroup(FEGroup *group, long time) {
    for (FEObject *object = (FEObject *)group->childList.head; object; object = (FEObject *)object->next) {
        UpdateObject(object, time);
        object->flags |= group->flags & 0x03c00000;
    }
}

void FEPackage::UpdateObject(FEObject *object, long elapsed) {
    if (object->flags & 0x1c00000) object->flags |= 0x2000000;
    else object->flags &= uHoldDirtyFlags | 0xfdffffff;
    FEScript *script = object->currentScript;
    long oldTime = script->time, end = script->unknown_c;
    script->time += lastDeltaTime;
    if (script->time < 0) script->time = 0;
    if (script->time >= end && executing) {
        if (script->unknown_18) {
            UpdateObjectTracks(object, script);
            long remainder = script->time - end;
            script->time = 0;
            if (script->events.count) IssueScriptMessages(engine, object, script, oldTime, end);
            script = (FEScript *)script->unknown_18;
            object->SetCurrentScript(script); script->time = remainder;
            if (script->events.count) IssueScriptMessages(engine, object, script, 0, remainder);
        } else {
            switch (script->unknown_14 & 3) {
            case 0:
                if (script->events.count) IssueScriptMessages(engine, object, script, oldTime, end);
                script->time = script->unknown_c + 1; break;
            case 1:
                if ((long)script->unknown_c > 0) {
                    if (script->events.count) IssueScriptMessages(engine, object, script, oldTime, end);
                    script->time %= (long)script->unknown_c;
                    if (script->events.count) IssueScriptMessages(engine, object, script, 0, script->time);
                    object->SetupMoveToTracks();
                } else script->time = 0;
                break;
            case 2:
                if ((long)script->unknown_c > 0) script->time %= (long)script->unknown_c * 2;
                else script->time = 0;
                break;
            }
        }
    } else if (script->time < end && executing && script->events.count) {
        switch (script->unknown_14 & 3) {
        case 0: IssueScriptMessages(engine, object, script, oldTime, script->time); break;
        case 1:
            if (script->time < oldTime) {
                IssueScriptMessages(engine, object, script, oldTime, end);
                IssueScriptMessages(engine, object, script, 0, script->time);
            } else IssueScriptMessages(engine, object, script, oldTime, script->time);
            break;
        case 2:
            if (oldTime < end) IssueScriptMessages(engine, object, script, oldTime, script->time);
            else {
                IssueScriptMessages(engine, object, script, oldTime - end, 0);
                IssueScriptMessages(engine, object, script, 0, script->time);
            }
            break;
        }
    }
    if (!(executing && oldTime == script->time && oldTime == (long)script->unknown_c + 1 && !(object->flags & 0x400000)))
        UpdateObjectTracks(object, script);
    switch (object->type) {
    case 5: UpdateGroup((FEGroup *)object, elapsed); break;
    case 4: ((FEListBox *)object)->Update((float)elapsed); break;
    case 6: ((FECodeListBox *)object)->Update((float)elapsed); break;
    case 7: if (executing) ((FEMovie *)object)->unknown_58 += elapsed; break;
    }
    if (executing == 1 && oldTime == script->time && oldTime == (long)script->unknown_c + 1 && !(object->flags & 0x400000))
        object->flags &= uHoldDirtyFlags | 0xfe7fffff;
    object->flags &= uHoldDirtyFlags | 0xffbfffff;
    if (object->flags & 0x1c00000) object->flags |= 0x2000000;
}

void FEPackage::UpdateObjectTracks(FEObject *object, FEScript *script) {
    long time = script->time;
    unsigned long *values = (unsigned long *)object->data;
    FEKeyTrack *track = script->tracks;
    unsigned char i, count;
    if (executing) {
        if (track && !track->dataOffset) {
            if (track->flags & 0x80) object->flags &= uHoldDirtyFlags | 0xff7fffff;
            else object->flags |= 0x800000;
            FEKeyInterpFast(track, time, values);
        } else object->flags &= uHoldDirtyFlags | 0xff7fffff;
        unsigned long cached = 0x80;
        if (((FEObjData *)object->data)->visible) {
            count = script->trackCount;
            for (i = 0; i < count; ++i, ++track) {
                if (track->dataOffset < 16) cached &= track->flags;
                FEKeyInterpFast(track, time, values + track->dataOffset);
            }
        }
        if (cached) object->flags &= uHoldDirtyFlags | 0xfeffffff;
        else object->flags |= 0x1000000;
    } else {
        if (track && !track->dataOffset) FEKeyInterp(track, time, values);
        if (((FEObjData *)object->data)->visible) {
            count = script->trackCount;
            for (i = 0; i < count; ++i, ++track)
                FEKeyInterp(track, time, values + track->dataOffset);
        }
    }
    if (object->flags & 0x1c00000) object->flags |= 0x2000000;
}

void FEPackage::Update(FEngine *owner, long time) {
    engine = owner;
    lastDeltaTime = time;
    for (FEObject *object = (FEObject *)objectList.head; object; object = (FEObject *)object->next) UpdateObject(object, time);
}
// Two message hashes, each sent to the package and to the button: one for the old button, one for the new.
// Reading them as focus lost and focus gained is inferred from this use; the hash names are unknown.
void FEPackage::SetCurrentButton(FEngine *owner, FEObject *button, bool notify) {
    if (notify) {
        if (currentButton) {
            owner->QueueMessage(0x55d1e635, 0, this, currentButton, 0);
            owner->QueueMessage(0x55d1e635, currentButton, this, (FEObject *)-5, 0);
        }
        if (button) {
            owner->QueueMessage(0xabc08912, 0, this, button, 0);
            owner->QueueMessage(0xabc08912, button, this, (FEObject *)-5, 0);
        }
    }
    currentButton = button;
}
int ResourceConnector::Callback(FEObject *object) {
    switch (object->type) {
    case 4:
        ConnectListBoxResources((FEListBox *)object);
        break;
    case 5:
    case 6:
        break;
    default:
        if (object->resourceIndex != 0xffff) {
            object->resourceHandle = (*requests)[object->resourceIndex].data;
            object->resourceData = (*requests)[object->resourceIndex].handle;
        }
        break;
    }
    return 1;
}

// Inferred inline helpers.
static inline void SetResource(FECellResource &resource, long handle, long index, long data) {
    resource.handle = handle;
    resource.data = data;
    resource.index = index;
}
static inline void GetResource(const FEResourceRequest &request, void *&handle, void *&data) {
    handle = request.handle;
    data = request.data;
}
// Both setters clamp to the last column or row; an empty list box stays at zero.
static inline void SetCurrentColumn(FEListBox *list, unsigned long column) {
    list->currentColumn = list->numColumns ? (column < list->numColumns ? column : list->numColumns - 1) : 0;
}
static inline void SetCurrentRow(FEListBox *list, unsigned long row) {
    list->currentRow = list->numRows ? (row < list->numRows ? row : list->numRows - 1) : 0;
}
static inline FEListBoxCell &CurrentCell(FEListBox *list) {
    return list->cells[list->currentRow * list->numColumns + list->currentColumn];
}
void ResourceConnector::ConnectListBoxResources(FEListBox *list) {
    SetCurrentColumn(list, 0);
    SetCurrentRow(list, 0);
    unsigned long rows = list->numRows, columns = list->numColumns;
    for (unsigned long row = 0; row < rows; ++row) {
        for (unsigned long column = 0; column < columns; ++column) {
            long index = CurrentCell(list).resource.index;
            if (index != -1) {
                void *handle, *data;
                GetResource((*requests)[index], handle, data);
                SetResource(list->GetPCellData(list->currentColumn, list->currentRow)->resource,
                            (long)handle, index, (long)data);
            } else SetResource(list->GetPCellData(list->currentColumn, list->currentRow)->resource, 0, -1, 0);
            list->IncrementCellByColumn();
        }
    }
}

// Stand-ins for functions the original linker dropped: the pool holds the file's bare name and the allocation labels :1030,
// :1032 and :1045 before SetNumLibraryRefs's :1079, and :1154 at the end. The labels lie where the package's resource
// requests are set up; what these functions allocated is a guess.
void *RemovedAllocateRequests(unsigned long count) {
    void *block = DWI_alloc("source/FEngine/FEPackage.cpp", count, 256);
    if (!block) block = new ("source/FEngine/FEPackage.cpp:1030") char[count];
    if (!block) block = new ("source/FEngine/FEPackage.cpp:1032") char[count];
    if (!block) block = new ("source/FEngine/FEPackage.cpp:1045") char[count];
    return block;
}

void FEPackage::ConnectObjectResources() {
    ResourceConnector connector;
    connector.package = this;
    connector.requests = &resourceRequests;
    ForAllObjects(connector);
}
void FEPackage::SetNumLibraryRefs(unsigned long count) {
    if (count == 0) {
        if (libraryRefs) delete[] libraryRefs;
        libraryRefs = (FELibraryReference *)count;
    } else {
        FELibraryReference *refs = new ("source/FEngine/FEPackage.cpp:1079") FELibraryReference[count];
        unsigned long keep = count;
        if (keep > libraryRefCount) keep = libraryRefCount;
        if (keep) {
            void *to = refs;
            void *from = libraryRefs;
            memcpy(to, from, keep * sizeof(FELibraryReference));
        }
        if (libraryRefs) delete[] libraryRefs;
        libraryRefs = refs;
        libraryRefCount = count;
    }
}
const FELibraryReference *FEPackage::FindLibraryReference(unsigned long id) const {
    for (unsigned long i = 0; i < libraryRefCount; i++) {
        if (libraryRefs[i].id == id) return &libraryRefs[i];
    }
    return 0;
}

// See RemovedAllocateRequests.
void *RemovedAllocate(unsigned long count) { return new ("source/FEngine/FEPackage.cpp:1154") char[count]; }
