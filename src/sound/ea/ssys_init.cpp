// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SndSystem.h"

#include "SndOptions.h"

#ifdef DECOMP_COMPARE
namespace Snd {
int System::Init(int version) {
    SNDSYSRECORDHEAD opts;
    SNDSYSRECORDHEAD *record = &opts;
    SNDSYS_getopts(record);
    switch (outputmode) {
    case OutputMode_0: opts.speakerMode = 1; break;
    case OutputMode_1: opts.speakerMode = 2; break;
    case OutputMode_8: opts.speakerMode = 4; break;
    default: break;
    }
    SNDSYS_setopts((SNDSYSRECORD *)record);
    SNDSYSI_init(pheap, heapsize, version);
    return 0;
}
}
#endif
