// SNDbankheadersize: a loaded bank's header size.
// Adapted from the Frontline decompilation (CC0); see docs/research/frontline-audio.md.
#include "SNDBank.h"
#include "SNDGlobals.h"

extern "C" int SNDbankheadersize(int bank) {
    return sndgs.banks[bank].header->headersize;
}
