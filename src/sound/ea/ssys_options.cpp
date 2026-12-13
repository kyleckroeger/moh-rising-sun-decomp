// AI-assisted reconstruction of the sound system front end's option setters and output mode; see docs/Sound.md.
#include "SndSystem.h"
#include "SndOptions.h"

namespace Snd {
int System::SetMaxBanks(int count) {
    SNDSYSRECORDHEAD opts;
    SNDSYSRECORDHEAD *record = &opts;
    SNDSYS_getopts(record);
    opts.maxBanks = count;
    SNDSYS_setopts((SNDSYSRECORD *)record);
    return 0;
}

int System::CapOutputMode(OutputMode mode, bool *supported) {
    SNDSYSRECORDHEAD opts;
    *supported = false;
    SNDSYS_getopts(&opts);
    switch (mode) {
    case OutputMode_1:
        if (opts.outputChannels > 1)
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
}
