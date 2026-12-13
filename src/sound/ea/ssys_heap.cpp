// AI-assisted reconstruction of the sound system front end's restore and heap selection; see docs/Sound.md.
#include "SndSystem.h"
#include "SndOptions.h"

namespace Snd {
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
        SNDSYSRECORDHEAD opts;
        SNDSYSRECORDHEAD *record = &opts;
        SNDSYS_getopts(record);
        opts.fastHeap = heap;
        opts.fastHeapSize = size;
        SNDSYS_setopts((SNDSYSRECORD *)record);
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
