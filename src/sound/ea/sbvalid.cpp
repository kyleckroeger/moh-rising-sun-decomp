// SNDBANKI_valid: 0 when a bank slot holds a usable bank, -8 for a bad or empty slot, -18 while the
// bank is still loading.
// Adapted from the Frontline decompilation (CC0); see docs/research/frontline-audio.md.
#include "SNDBank.h"
#include "SNDGlobals.h"

int SNDBANKI_valid(int bank) {
    SNDBANKSLOT* slots;

    if (bank < 0 || bank >= sndgs.opts.bankCount)
        return -8;
    slots = sndgs.banks;
    if (!slots[bank].header)
        return -8;
    if (slots[bank].loading)
        return -18;
    return 0;
}
