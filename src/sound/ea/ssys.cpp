// The sound system's C++ front end (ssys.cpp): option setters, the output mode, start-up and shut-down, and the heaps.
// AI-assisted reconstruction from GR8E69. See docs/Sound.md and docs/research/sound-controls.md.
#include "SNDGlobals.h"
#include "SndSystem.h"

// Descriptive inline wrappers: SetVoices and Init pass the record's address through one argument
// copy per call. The class or function they belonged to is not known.
static inline void GetSystemOptions(SNDSYSTEM *opts) { SNDSYS_getopts(opts); }
static inline void SetSystemOptions(SNDSYSTEM *opts) { SNDSYS_setopts(opts); }

namespace Snd {
void *pheap = 0;
OutputMode outputmode = OutputMode_8;
int heapsize;

int System::SetMaxBanks(int count) {
    SNDSYSTEM opts;
    SNDSYSTEM *record = &opts;
    SNDSYS_getopts(record);
    opts.opts.bankCount = count;
    SNDSYS_setopts(record);
    return 0;
}

int System::CapOutputMode(OutputMode mode, bool *supported) {
    SNDSYSTEM opts;
    *supported = false;
    SNDSYS_getopts(&opts);
    switch (mode) {
    case OutputMode_1:
        if (opts.caps.maxSpeakers > 1)
            *supported = true;
        break;
    case OutputMode_0:
    case OutputMode_8:
        *supported = true;
        break;
    case OutputMode_2:
    case OutputMode_3:
    case OutputMode_4:
    case OutputMode_5:
        break;
    }
    return 0;
}

int System::SetOutputMode(OutputMode mode) {
    bool supported;
    CapOutputMode(mode, &supported);
    int result;
    if (supported) {
        outputmode = mode;
        result = 0;
    } else {
        result = -5;
    }
    return result;
}

int System::SetVoices(Device device, int count) {
    SNDSYSTEM opts;
    GetSystemOptions(&opts);
    switch (device) {
    case Device_Main: opts.opts.mixVoices = count; break;
    case Device_Fast: opts.opts.dspVoices = count; break;
    default: return -5;
    }
    SetSystemOptions(&opts);
    return 0;
}

int System::SetSndLoadsIopModules(bool) {
    return -5;
}

int System::Init(int version) {
    SNDSYSTEM opts;
    GetSystemOptions(&opts);
    switch (outputmode) {
    case OutputMode_0: opts.opts.speakers = 1; break;
    case OutputMode_1: opts.opts.speakers = 2; break;
    case OutputMode_8: opts.opts.speakers = 4; break;
    default: break;
    }
    SetSystemOptions(&opts);
    SNDSYSI_init(pheap, heapsize, version);
    return 0;
}

int System::Restore() {
    SNDSYS_restore();
    pheap = 0;
    return 0;
}

int Memory::SetHeap(Device device, void *heap, int size) {
    switch (device) {
    case Device_Main:
        pheap = heap;
        heapsize = size;
        break;
    case Device_Fast: {
        SNDSYSTEM opts;
        SNDSYSTEM *record = &opts;
        SNDSYS_getopts(record);
        opts.opts.aramBase = (unsigned int)heap;
        opts.opts.aramSize = size;
        SNDSYS_setopts(record);
        break;
    }
    default:
        return -5;
    }
    return 0;
}

int Memory::SetHeapFastRam(void *, int) {
    return -5;
}
}
