// FEPackageReader.cpp: reads a package file's chunks and builds its objects, scripts and responses.
// See docs/Frontend.md, docs/research/feng-packages.md and docs/research/feng-lifecycle.md.
#include "FEListBox.h"
#include "FEGroup.h"
#include "FEngElements.h"
#include "FEPackageReader.h"
#include "FEngine.h"
#include "ShellManager.h"
#include "FEScript.h"
#include "FEMessageResponse.h"
#include "FETypeNode.h"
#include "FEngInterpolation.h"
#include <string.h>

FEPackageReader::FEPackageReader() { Reset(); }
FEPackageReader::~FEPackageReader() {}
void FEPackageReader::Reset() {
    root = 0;
    package = 0;
    object = 0;
    parentGroup = 0;
    parent = 0;
    typeCount = 0;
    types = 0;
    scriptCount = 0;
    objectCount = 0;
    buttonIndex = 0;
    buttonCount = 0;
}

FEPackage *FEPackageReader::Load(const void *data, FEGameInterface *gameInterface, FEngine *feng, bool library, bool keep, bool noInterp) {
    FEPackage *result = 0;
    Reset();
    skipInterp = noInterp;
    isLibrary = library;
    keepExisting = keep;
    root = (FEChunk *)data;
    game = gameInterface;
    engine = feng;
    if (ReadHeaderChunk() && ReadTypeSizes() && ReadReferencedPackagesChunk() && ReadLibraryRefsChunk() && ReadResourceChunk() && ReadObjectChunk() && ReadPackageResponseChunk() && ReadMessageTargetListChunk()) {
        package->unknown_1c = skipInterp;
        if (package->Startup(game)) {
            result = package;
            package = 0;
        }
    }
    delete package;
    package = 0;
    return result;
}

FEChunk *FEPackageReader::FindChild(FEChunk *parent, unsigned long id) {
    FEChunk *end = (FEChunk *)((char *)parent + FESwap(parent->size)) + 1;
    FEChunk *child = parent + 1;
    // The target reads the sentinel header at end as well as the children.
    while (FESwap(child->id) != id && child != end)
        child = (FEChunk *)((char *)child + FESwap(child->size)) + 1;
    if (FESwap(child->id) == id) return child;
    return 0;
}

unsigned long FEPackageReader::GetTypeSize(unsigned long type) {
    for (unsigned long i = 0; i < typeCount; i++) {
        if (FESwap(types[i].type) == type) return FESwap(types[i].size);
    }
    return 0;
}

int FEPackageReader::ReadTypeSizes() {
    FEChunk *chunk = FindChild(root, 0x53707954);
    if (!chunk) return 1;
    typeCount = FESwap(chunk->size) / sizeof(FETypeSize);
    types = (FETypeSize *)(chunk + 1);
    return 1;
}

int FEPackageReader::ReadHeaderChunk() {
    FEChunk *file = root;
    if (FESwap(file->id) != 0xe76e4546) return 0;
    FEChunk *head = file + 1;
    if (FESwap(head->id) != 0x64486b50) return 0;
    FEPackageHeader *header = (FEPackageHeader *)(head + 1);
    if (FESwap(header->version) <= 0x1ffff) return 0;
    package = new ("source/FEngine/FEPackageReader.cpp:188") FEPackage;
    package->currentButton = 0;
    const char *name = (const char *)file + 40;
    objectCount = FESwap(header->objectCount);
    scriptCount = FESwap(header->scriptCount);
    const char *fileName = name + FESwap(header->nameLength);
    package->SetName(name);
    package->SetFilename(fileName);
    return 1;
}

int FEPackageReader::ReadReferencedPackagesChunk() {
    FEChunk *chunk = FindChild(root, 0x4c62694c);
    if (!chunk) return 1;
    unsigned long *body = (unsigned long *)(chunk + 1);
    unsigned long count = FESwap(*body), *offsets = body + 1;
    FEMinList &names = package->referencedPackages;
    FENode *name;
    for (unsigned long i = 0; i < count; ++i) {
        name = new FENode;
        name->SetName((char *)body + FESwap(offsets[i]));
        names.AddNode(names.tail, name);
    }
    for (name = (FENode *)names.head; name; name = (FENode *)name->next) {
        FEPackage *library = engine->FindLibraryPackage(name->hash);
        if (!library) {
            unsigned char *allocation;
            bool release;
            int data = game->GetPackageData(name->name, &allocation, release);
            if (!data) return 0;
            library = engine->LoadPackage((const void *)data, true);
            if (release && allocation) delete[] allocation;
            if (!library) return 0;
            game->PackageWasLoaded(library);
            library->libraryUseCount = 1;
            engine->AddToLibraryList(library);
        } else ++library->libraryUseCount;
    }
    return 1;
}

int FEPackageReader::ReadLibraryRefsChunk() {
    FEChunk *chunk = FindChild(root, 0x5262694c);
    if (!chunk) return package->referencedPackages.count == 0;
    unsigned long size = FESwap(chunk->size);
    unsigned long count = size / 12;
    if (size != count * 12) return 0;
    FEFileLibraryRef *in = (FEFileLibraryRef *)(chunk + 1);
    package->SetNumLibraryRefs(count);
    FELibraryReference *out = package->libraryRefs;
    for (unsigned long i = 0; i < count; i++) {
        out->id = FESwap(in->id);
        out->unknown_4 = FESwap(in->unknown_4);
        out->unknown_8 = FESwap(in->unknown_8);
        in++;
        out++;
    }
    return 1;
}
int FEPackageReader::ReadResourceChunk() {
    FEChunk *chunk = FindChild(root, 0xcc736552);
    if (!chunk) return 0;
    FEChunk *names = chunk + 1;
    if (FESwap(names->id) != 0x6d4e7352) return 0;
    FEChunk *requests = (FEChunk *)((char *)names + FESwap(names->size) + 8);
    if (FESwap(requests->id) != 0x71527352) return 0;
    unsigned long *in = (unsigned long *)(requests + 1);
    unsigned long count = FESwap(*in++);
    package->resourceCount = count;
    if (count) {
        package->resourceRequests = new ("source/FEngine/FEPackageReader.cpp:323") FEResourceRequest[count];
        package->resourceNames = new ("source/FEngine/FEPackageReader.cpp:324") char[FESwap(names->size)];
        void *nameData = names + 1;
        for (unsigned long i = 0; i < count; i++) {
            package->resourceRequests[i].id = FESwap(in[0]);
            package->resourceRequests[i].name = (char *)FESwap(in[1]);
            package->resourceRequests[i].type = FESwap(in[2]);
            package->resourceRequests[i].unknown_c = FESwap(in[3]);
            package->resourceRequests[i].handle = (void *)FESwap(in[4]);
            package->resourceRequests[i].data = (void *)FESwap(in[5]);
            in += 6;
        }
        void *nameCopy = package->resourceNames;
        memcpy(nameCopy, nameData, FESwap(names->size));
        for (unsigned long j = 0; j < count; j++) {
            package->resourceRequests[j].name += (unsigned long)package->resourceNames;
        }
    }
    return 1;
}
int FEPackageReader::ReadPackageResponseChunk() {
    FEChunk *chunk = FindChild(root, 0x52676b50);
    if (chunk) ReadMessageResponseTags((FETag *)(chunk + 1), FESwap(chunk->size), true);
    return 1;
}
int FEPackageReader::ReadObjectChunk() {
    FEChunk *chunk = FindChild(root, 0xcc6a624f);
    if (!chunk) return 0;
    FEChunk *current = chunk + 1;
    FEChunk *end = (FEChunk *)((char *)chunk + FESwap(chunk->size) + 8);
    if (!current || !end) return 0;
    while (FESwap(current->id) != 0xea624f46 && current < end) {
        if (FESwap(current->id) == 0x6e747542) {
            buttonCount = FESwap(((unsigned long *)(current + 1))[0]);
            package->buttonMap.SetCount(buttonCount);
        }
        current = (FEChunk *)((char *)current + FESwap(current->size) + 8);
    }
    while (current < end) {
        FEChunk *tag = current + 1;
        FEChunk *tagEnd = (FEChunk *)((char *)current + FESwap(current->size) + 8);
        object = 0;
        parentGroup = 0;
        while (tag < tagEnd) {
            switch (FESwap(tag->id)) {
            case 0x446a624f:
                if (!ReadObjectTags((FETag *)(tag + 1), FESwap(tag->size))) return 0;
                break;
            case 0x70726353:
                ReadScriptTags((FETag *)(tag + 1), FESwap(tag->size));
                break;
            case 0x5267734d:
                ReadMessageResponseTags((FETag *)(tag + 1), FESwap(tag->size), false);
                break;
            }
            tag = (FEChunk *)((char *)tag + FESwap(tag->size) + 8);
        }
        if (object) {
            if (object->type == 4) ((FEListBox *)object)->RecalculateCummulative();
            else if (object->type == 6) ((FECodeListBox *)object)->FillAllCells();
            FEScript *script;
            for (script = (FEScript *)object->scriptList.head; script; script = (FEScript *)script->next) {
                if (script->unknown_18) script->unknown_18 = (unsigned long)object->FindScript(script->unknown_18);
            }
            script = object->FindScript(0x1744b3);
            object->SetCurrentScript(script);
            script->time = 0;
            if (!skipInterp) {
                for (unsigned char track = 0; track < (unsigned long)script->trackCount; track++) FEKeyInterp(script, track, 0, object);
            }
            if (parentGroup) parentGroup->childList.AddTail(object);
            else package->objectList.AddTail(object);
        }
        current = (FEChunk *)((char *)current + FESwap(current->size) + 8);
    }
    return 1;
}
FEObject *FEPackageReader::CreateObject(unsigned long type) {
    FEObject *created;
    switch (type) {
    case 2:
        created = new ("source/FEngine/FEPackageReader.cpp:469") FEString(type);
        break;
    case 4:
        created = new ("source/FEngine/FEPackageReader.cpp:473") FEListBox;
        break;
    case 6:
        created = new ("source/FEngine/FEPackageReader.cpp:477") FECodeListBox;
        ((FECodeListBox *)created)->game = game;
        break;
    case 5:
        created = new ("source/FEngine/FEPackageReader.cpp:482") FEGroup(type);
        break;
    case 1:
        created = new ("source/FEngine/FEPackageReader.cpp:486") FEImage(type);
        break;
    case 7:
        created = new ("source/FEngine/FEPackageReader.cpp:490") FEMovie(type);
        break;
    case 9:
        created = new ("source/FEngine/FEPackageReader.cpp:494") FEColoredImage(type);
        break;
    case 10:
        created = new ("source/FEngine/FEPackageReader.cpp:498") FEAnimImage(type);
        break;
    case 11:
        created = new ("source/FEngine/FEPackageReader.cpp:502") FESimpleImage(type);
        break;
    case 0:
        return 0;
    default:
        created = new ("source/FEngine/FEPackageReader.cpp:509") FEObject;
        break;
    }
    created->type = type;
    created->SetDataSize(GetTypeSize(type));
    return created;
}

int FEPackageReader::ReadObjectTags(FETag *tag, unsigned long size) {
    FETag *end = (FETag *)((char *)tag + size);
    isReference = 0;
    while (tag < end) {
        switch (FESwapShort(tag->id)) {
        case 0x744f:
            object = CreateObject(FETagLong(tag, 0));
            break;
        case 0x6e4f:
            if (isLibrary) object->SetName((const char *)(tag + 1));
            break;
        case 0x504f: {
            object->guid = FETagLong(tag, 0);
            object->hash = FETagLong(tag, 1);
            object->flags = FETagLong(tag, 2);
            object->resourceIndex = FETagLong(tag, 3);
            if (object->flags & 0x100000) {
                int found = FindReferencedObject(object->guid, &referencedObject, &referencedPackage);
                if (!found) {
                    delete object;
                    object = 0;
                    return 0;
                }
                isReference = 1;
                object->flags |= referencedObject->flags;
                if (object->resourceIndex == 0xffff) {
                    object->resourceData = referencedObject->resourceData;
                    object->resourceHandle = referencedObject->resourceHandle;
                }
                FEObject *clone;
                if (referencedObject->type != 5) clone = referencedObject->Clone(true);
                else clone = new FEGroup(*(FEGroup *)referencedObject, false, true);
                clone->SetName(object->name);
                clone->guid = object->guid;
                clone->hash = object->hash;
                clone->flags = object->flags;
                clone->resourceIndex = object->resourceIndex;
                clone->resourceData = object->resourceData;
                clone->resourceHandle = object->resourceHandle;
                delete object;
                object = clone;
                for (FEScript *script = (FEScript *)clone->scriptList.head; script; script = (FEScript *)script->next) {
                    if (script->unknown_18) script->unknown_18 = ((FEScript *)script->unknown_18)->hash;
                }
            }
            if (object->flags & 0x10000000) {
                package->buttonMap.buttons[buttonIndex] = object;
                buttonIndex++;
            }
            break;
        }
        case 0x4150:
            if (!parent || parent->guid != FETagLong(tag, 0)) parent = package->FindObjectByGUID(FETagLong(tag, 0));
            parentGroup = (FEGroup *)parent;
            break;
        case 0x4153: {
            unsigned long count = FESwapShort(tag->size) >> 2;
            for (unsigned long i = 0; i < count; i++) {
                ((unsigned long *)object->data)[i] = FETagLong(tag, i);
            }
            break;
        }
        default:
            if (object) {
                switch (object->type) {
                case 2:
                    ProcessStringTag(tag);
                    break;
                case 4:
                    ProcessListBoxTag(tag);
                    break;
                case 6:
                    ProcessCodeListBoxTag(tag);
                    break;
                case 1:
                case 9:
                case 10:
                    ProcessImageTag(tag);
                    break;
                }
            }
            break;
        }
        tag = (FETag *)((char *)tag + (FESwapShort(tag->size) + 4));
    }
    return 1;
}
void FEPackageReader::ProcessStringTag(FETag *tag) {
    FEString *string = (FEString *)object;
    switch (FESwapShort(tag->id)) {
    case 0x6253:
        string->text.SetLength(FETagLong(tag, 0));
        break;
    case 0x7453: {
        string->text = (const short *)(tag + 1);
        short *c = string->text.text;
        while (*c) {
            short value = *c;
            *c = ((value >> 8) & 0xff) | (value << 8);
            c++;
        }
        break;
    }
    case 0x6a53:
        string->unknown_68 = FETagLong(tag, 0);
        break;
    case 0x6c53:
        string->unknown_6c = FETagLong(tag, 0);
        break;
    case 0x7753:
        string->unknown_70 = FETagLong(tag, 0);
        break;
    case 0x4c53:
        if (isLibrary) string->SetLabel((const char *)(tag + 1));
        break;
    case 0x4853:
        string->labelHash = FETagLong(tag, 0);
        string->flags |= 0x400000;
        if (FEString::pLabelCallback) FEString::pLabelCallback->LabelRead(string);
        break;
    }
}
void FEPackageReader::ProcessImageTag(FETag *tag) {
    FEImage *image = (FEImage *)object;
    if (FESwapShort(tag->id) == 0x6649) image->unknown_58 = FESwap(*(unsigned long *)(tag + 1));
}

// Inferred helper: keeps a column or row inside the list.
static inline unsigned long InsideList(unsigned long index, unsigned long count) {
    return count ? (index < count ? index : count - 1) : 0;
}
// Inferred helper: a tag word holding a float.
static inline float FETagFloat(FETag *tag, int index) {
    unsigned long bits = FETagLong(tag, index);
    return *(float *)&bits;
}
// Inferred helper.
static inline void SetCurrentCellRect(FEListBox *list, const FECellImageRect &rect) {
    list->GetPCellData(list->currentColumn, list->currentRow)->ImageRect() = rect;
}
void FEPackageReader::ProcessListBoxTag(FETag *tag) {
    FEListBox *list = (FEListBox *)object;
    switch (FESwapShort(tag->id)) {
    case 0x644c: {
        unsigned long *data = (unsigned long *)(tag + 1);
        list->SetNumColumns(FESwap(data[0]));
        list->SetNumRows(FESwap(data[1]));
        columnIndex = rowIndex = cellIndex = -1;
        list->currentColumn = InsideList(0, list->numColumns);
        list->currentRow = InsideList(0, list->numRows);
        break;
    }
    case 0x774c: list->SetAutoWrap(FETagLong(tag, 0) != 0); break;
    case 0x764c: {
        FEPoint size(FETagFloat(tag, 0), FETagFloat(tag, 1));
        *(FEPoint *)&list->unknown_64 = size;
        break;
    }
    case 0x734c: {
        FEPoint size(FETagFloat(tag, 0), FETagFloat(tag, 1));
        *(FEPoint *)&list->unknown_7c = size;
        break;
    }
    case 0x634c: {
        ++columnIndex;
        FEListEntryData &entry = list->columns[columnIndex];
        entry.size = FETagFloat(tag, 0);
        entry.unknown_8 = FETagLong(tag, 1);
        break;
    }
    case 0x724c: {
        ++rowIndex;
        FEListEntryData &entry = list->rows[rowIndex];
        entry.size = FETagFloat(tag, 0);
        entry.unknown_8 = FETagLong(tag, 1);
        break;
    }
    case 0x6343: {
        ++cellIndex;
        if (cellIndex) list->IncrementCellByColumn();
        const FEColor &color = FEColor(FETagLong(tag, 0));
        list->GetPCellData(list->currentColumn, list->currentRow)->resourceIndex = (unsigned long)color;
        break;
    }
    case 0x7343: {
        FEPoint scale(FETagFloat(tag, 0), FETagFloat(tag, 1));
        list->GetPCellData(list->currentColumn, list->currentRow)->unknown_4 = scale;
        break;
    }
    case 0x7243: {
        long handle = 0, data = 0;
        unsigned long index = FETagLong(tag, 0);
        FECellResource &resource = list->GetPCellData(list->currentColumn, list->currentRow)->resource;
        resource.handle = handle;
        resource.data = data;
        resource.index = index;
        break;
    }
    case 0x5443: list->SetCellType(FETagLong(tag, 0)); break;
    case 0x7443: list->SetCellString((const short *)(tag + 1)); break;
    case 0x6943: {
        FECellImageRect rect;
        rect.left = FETagFloat(tag, 0);
        rect.top = FETagFloat(tag, 1);
        rect.right = FETagFloat(tag, 2);
        rect.bottom = FETagFloat(tag, 3);
        SetCurrentCellRect(list, rect);
        break;
    }
    }
}
void FEPackageReader::ProcessCodeListBoxTag(FETag *tag) {
    FECodeListBox *list = (FECodeListBox *)object;
    switch (FESwapShort(tag->id)) {
    case 0x444c: list->Initialize(FETagLong(tag, 0), FETagLong(tag, 1)); break;
    case 0x764c: {
        FEPoint size(FETagFloat(tag, 0), FETagFloat(tag, 1));
        list->unknown_80 = size;
        break;
    }
    case 0x4953: list->AllocateStrings(FETagLong(tag, 0), FETagLong(tag, 1)); break;
    case 0x744c:
        list->listFlags &= 1;
        list->listFlags |= FETagLong(tag, 0) & ~1;
        break;
    case 0x6a4c: list->SetCellJustification(0, 0, FETagLong(tag, 0), list->numColumns, list->numRows); break;
    case 0x6343: list->SetCellColor(0, 0, FETagLong(tag, 0), list->numColumns, list->numRows); break;
    case 0x7343: {
        FEPoint scale(FETagFloat(tag, 0), FETagFloat(tag, 1));
        list->SetCellScale(0, 0, scale, list->numColumns, list->numRows);
        break;
    }
    }
}

#define TagShort(tag) FESwapShort(*(unsigned short *)((tag) + 1))
// Inferred setters: the word-sized arguments give the target's full word loads.
static inline void SetKeyType(FEKeyTrack &track, unsigned long type) { track.unknown_0 = type; }
static inline void SetValueSize(FEKeyTrack &track, unsigned long size) { track.valueSize = size; }
static inline void SetDataOffset(FEKeyTrack &track, unsigned long offset) { track.dataOffset = offset >> 2; }
int FEPackageReader::ReadScriptTags(FETag *tag, unsigned long size) {
    char *end = (char *)tag + size;
    long index = -1;
    FEScript *script = 0;
    FEKeyTrack *track = 0;
    long offset = 0;
    while ((char *)tag < end) {
        switch (FESwapShort(tag->id)) {
        case 0x6e53:
            script = new FEScript;
            script->time = 0;
            if (keepExisting) script->SetName((const char *)(tag + 1));
            index = -1;
            offset = 0;
            break;
        case 0x6853:
            script->hash = FETagLong(tag, 0);
            script->unknown_c = FETagLong(tag, 1);
            script->unknown_14 = FETagLong(tag, 2);
            script->SetTrackCount(FETagLong(tag, 3));
            break;
        case 0x6353: script->unknown_18 = FETagLong(tag, 0); break;
        case 0x4953:
            track = 0;
            script = object->FindScript(FETagLong(tag, 0));
            break;
        case 0x6c53: script->unknown_c = FETagLong(tag, 0); break;
        case 0x6653:
            if (script) script->unknown_14 = FETagLong(tag, 0);
            break;
        case 0x4946: {
            unsigned char *bytes = (unsigned char *)(tag + 1);
            ++index;
            track = &script->tracks[index];
            track->unknown_0 = bytes[0];
            track->valueSize = bytes[1];
            track->unknown_2 = bytes[2];
            track->flags = bytes[3];
            track->lastKeyTime = FESwap(*(unsigned long *)(bytes + 4));
            track->dataOffset = offset;
            offset += track->valueSize >> 2;
            break;
        }
        case 0x6f54: track->dataOffset = TagShort(tag); break;
        case 0x6954:
            if (script) {
                unsigned short kind = TagShort(tag);
                track = script->FindTrack((FEKeyTrack_Indices)kind);
                if (!track) {
                    FEKeyTrack *replacement = new FEKeyTrack[script->trackCount + 1];
                    unsigned long source = 0;
                    FETypeNode *type = engine->typeLib.FindType(object->type);
                    FEFieldNode *field = (FEFieldNode *)type->fields.FindNode(kind);
                    FEKeyTrack *old = script->tracks;
                    for (unsigned long i = 0; i <= (unsigned long)script->trackCount; ++i) {
                        if (old && source < (unsigned long)script->trackCount &&
                            (!field || old[source].dataOffset < field->offset / 4)) {
                            replacement[i] = old[source++];
                        } else {
                            FEKeyTrack &added = replacement[i];
                            SetKeyType(added, field->keyType);
                            SetValueSize(added, field->size);
                            added.unknown_2 = 1;
                            added.flags = 0;
                            added.lastKeyTime = script->unknown_c;
                            SetDataOffset(added, field->offset);
                            track = &added;
                            field = 0;
                        }
                    }
                    if (script->tracks) delete[] script->tracks;
                    script->tracks = replacement;
                    ++script->trackCount;
                }
            }
            break;
        case 0x7454:
            if (script) track->unknown_2 = TagShort(tag);
            break;
        case 0x6154:
            if (script) track->flags = TagShort(tag);
            break;
        case 0x6254: {
            track->baseKey.time = FETagLong(tag, 0);
            unsigned long words = track->valueSize >> 2;
            for (unsigned long i = 0; i < words; ++i)
                track->baseKey.value.word[i] = FETagLong(tag, i + 1);
            break;
        }
        case 0x644b: {
            unsigned long stride = track->valueSize + 4;
            unsigned long count = FESwapShort(tag->size) / stride;
            unsigned long words = (stride >> 2) - 1;
            FERefList &keys = track->keys;
            unsigned long i = 0;
            unsigned char *data = (unsigned char *)(tag + 1);
            if (keys.isReference) keys.ReferenceList(0);
            do {
                FEKeyNode *key;
                if (i) key = new FEKeyNode;
                else key = &track->baseKey;
                key->time = FESwap(*(unsigned long *)data);
                unsigned long *values = (unsigned long *)(data + 4);
                for (unsigned long word = 0; word < words; ++word)
                    key->value.word[word] = FESwap(values[word]);
                if (i) track->keys.AddTail(key);
                data += stride;
                ++i;
            } while (i < count);
            break;
        }
        case 0x5645: {
            unsigned long count = FESwapShort(tag->size) / 12;
            FEEventList &events = script->events;
            events.SetCount(count);
            FEEvent *event = events.events;
            unsigned long *value = (unsigned long *)(tag + 1);
            do {
                event->message = FESwap(value[0]);
                event->target = FESwap(value[1]);
                event->time = FESwap(value[2]);
                ++event;
                value += 3;
            } while (--count);
            break;
        }
        }
        tag = (FETag *)((char *)tag + (FESwapShort(tag->size) + 4));
    }
    if (!isReference) object->scriptList.AddTail(script);
    if (script->hash == 0x1744b3) object->currentScript = script;
    return 1;
}

int FEPackageReader::ReadMessageResponseTags(FETag *tag, unsigned long size, bool forPackage) {
    FETag *end = (FETag *)((char *)tag + size);
    FEMessageResponse *message = 0;
    FEResponse *response = 0;
    if (tag >= end) return 1;
    long offset = -12;
    do {
        switch (FESwapShort(tag->id)) {
        case 0x694d:
        {
            message = 0;
            long id = FETagLong(tag, 0);
            if (!forPackage && isReference) message = object->FindResponse(id);
            if (!message) {
                message = new FEMessageResponse;
                message->message = id;
                if (forPackage) package->responseList.AddTail(message);
                else object->responseList.AddTail(message);
            } else {
                message->PurgeResponses();
            }
            offset = -12;
            break;
        }
        case 0x434d:
            message->SetCount(FETagLong(tag, 0));
            break;
        case 0x6952:
            offset += 12;
            response = (FEResponse *)((char *)message->responses + offset);
            response->id = FETagLong(tag, 0);
            break;
        case 0x7552:
            response->param = (char *)FETagLong(tag, 0);
            break;
        case 0x7352:
            response->SetParam((const char *)(tag + 1));
            break;
        case 0x7452:
            response->value = FETagLong(tag, 0);
            break;
        }
        tag = (FETag *)((char *)tag + (FESwapShort(tag->size) + 4));
    } while (tag < end);
    return 1;
}

int FEPackageReader::ReadMessageTargetListChunk() {
    FEChunk *chunk = FindChild(root, 0x67726154);
    if (chunk) {
        FETag *tag = (FETag *)(chunk + 1);
        unsigned long index = 0;
        char *end = (char *)tag + FESwap(chunk->size);
        while ((char *)tag < end) {
            switch (FESwapShort(tag->id)) {
            case 0x6354: {
                unsigned long count = FETagLong(tag, 0);
                package->messageTargetCount = count;
                package->messageTargets = new ("source/FEngine/FEPackageReader.cpp:1225") FEMsgTargetList[count];
                break;
            }
            case 0x744d: {
                unsigned long count = (FESwapShort(tag->size) >> 2) - 1;
                package->messageTargets[index].message = FETagLong(tag, 0);
                package->messageTargets[index].Allocate(count);
                unsigned long *guids = (unsigned long *)(tag + 1) + 1;
                for (unsigned long i = 0; i < count; ++i) {
                    FEObject *target = package->FindObjectByGUID(FESwap(*guids++));
                    package->messageTargets[index].AppendTarget(target);
                }
                ++index;
                break;
            }
            }
            tag = (FETag *)((char *)tag + (FESwapShort(tag->size) + 4));
        }
    }
    return 1;
}

int FEPackageReader::FindReferencedObject(unsigned long guid, FEObject **foundObject, FEPackage **foundPackage) {
    *foundObject = 0;
    *foundPackage = 0;
    const FELibraryReference *reference = package->FindLibraryReference(guid);
    if (!reference) return 0;
    *foundPackage = engine->FindLibraryPackage(reference->unknown_4);
    if (!*foundPackage) return 0;
    *foundObject = (*foundPackage)->FindObjectByGUID(reference->unknown_8);
    return *foundObject != 0;
}
