// AI-assisted reconstruction from GR8E69; see docs/research/feng-animation-lists.md.
#include "FEngInterpolation.h"
#include <string.h>

void FEInterpNone(FEScript *script, unsigned char index, long time, void *out) {
    FEKeyTrack *track = &script->tracks[index];
    FEInterpNone(track, time, (long *)out + track->dataOffset);
}

void FEInterpNone(FEKeyTrack *track, long time, void *out) {
    unsigned long valueSize = track->valueSize;
    unsigned long keySize = valueSize + sizeof(long);
    if (time <= track->lastKeyTime) {
        FEKeyNode *key = track->GetKeyAt(time);
        if (key->prev && key->time > time)
            memcpy(out, &((FEKeyNode *)key->prev)->value, valueSize);
        else
            memcpy(out, &key->value, keySize - sizeof(long));
    } else {
        FEKeyNode *key = track->GetKeyAt(track->lastKeyTime - time);
        if (key->next && key->time < time)
            memcpy(out, &((FEKeyNode *)key->next)->value, valueSize);
        else
            memcpy(out, &key->value, keySize - sizeof(long));
    }
}
