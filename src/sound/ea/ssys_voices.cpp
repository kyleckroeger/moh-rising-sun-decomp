// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SndSystem.h"

#include "SndOptions.h"

#ifdef DECOMP_COMPARE
namespace Snd {
int System::SetVoices(Device device, int count) {
    SNDSYSRECORDHEAD opts;
    SNDSYSRECORDHEAD *record = &opts;
    SNDSYS_getopts(record);
    switch (device) {
    case Device_Main: opts.mainVoices = count; break;
    case Device_Fast: opts.fastVoices = count; break;
    default: return -5;
    }
    SNDSYS_setopts((SNDSYSRECORD *)record);
    return 0;
}
}
#endif
