// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#include "FEScript.h"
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
