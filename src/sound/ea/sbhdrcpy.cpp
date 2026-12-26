// SNDbankheadercopy: copy a bank's header to new memory and use that copy.
// Adapted from the Frontline decompilation (CC0); see docs/research/frontline-audio.md.
#include "SNDBank.h"
#include "SNDGlobals.h"

extern "C" {
int SNDbankheadersize(int);
void* memmove(void*, const void*, unsigned long);
}

extern "C" int SNDbankheadercopy(void* buffer, int bank) {
    int result = 0;
    int size = SNDbankheadersize(bank);

    if (size < 0) {
        result = size;
    } else {
        memmove(buffer, sndgs.banks[bank].header, size);
        sndgs.banks[bank].header = (BANKVER5*)buffer;
    }
    return result;
}
