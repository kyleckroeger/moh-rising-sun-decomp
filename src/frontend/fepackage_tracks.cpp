// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#include "FEngInterpolation.h"
#include "FEPackage.h"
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
