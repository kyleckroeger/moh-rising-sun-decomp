// AI-assisted GR8E69 reconstruction; see docs/research/feng-lifecycle.md.
#include "FEPackageReader.h"
#include "FEngine.h"
#include "FETypeNode.h"
#include "FEScript.h"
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
