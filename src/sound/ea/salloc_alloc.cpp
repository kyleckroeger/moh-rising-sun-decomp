// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundGlobals.h"

extern "C" short sndvoicereserved[6];
extern "C" int SNDstop(int);

int SNDVOICEI_isreserved(int voice, int count) {
    for (int i = 0; i < count; ++i)
        if (sndvoicereserved[i] == voice)
            return 1;
    return 0;
}

int SNDVOICEI_alloc(int channels, int priority, int *handle, int low, int high) {
    static unsigned int lasthandle = 0;
    int reserved = 0;
    int result = -9;
    int i, voice, best;
    unsigned int oldest;
    SNDVOICEVIEW *entry;
    for (i = 0; i < channels; ++i)
        sndvoicereserved[i] = -1;
    lasthandle += 256;
    if ((int)lasthandle < 0)
        lasthandle = 0;

    // Prefer unused voices in age order, reserving each channel once.
    for (i = reserved; i < channels; ++i) {
        best = -1;
        oldest = ~0u;
        for (voice = low; voice < high; ++voice) {
            entry = &sndgs.voices[voice];
            if (!entry->state && !SNDVOICEI_isreserved(voice, reserved) && entry->tick < oldest) {
                oldest = entry->tick;
                best = voice;
            }
        }
        if (best >= 0)
            sndvoicereserved[reserved++] = best;
    }

    // Then consider stealing the lowest priority, breaking ties by age.
    for (i = reserved; i < channels; ++i) {
        int limit = priority;
        if (!sndgs.field3c)
            --limit;
        best = -1;
        oldest = ~0u;
        for (voice = low; voice < high; ++voice) {
            if (SNDVOICEI_isreserved(voice, reserved))
                continue;
            entry = &sndgs.voices[voice];
            if (entry->priority > 100)
                continue;
            if (entry->priority < limit) {
                limit = entry->priority;
                oldest = entry->tick;
                best = voice;
            } else if (entry->priority == limit && entry->tick < oldest) {
                oldest = entry->tick;
                best = voice;
            }
        }
        if (best >= 0) {
            sndvoicereserved[reserved++] = best;
            if (reserved >= channels)
                break;
        }
    }

    // Only a complete set is committed. The lowest index becomes the master.
    if (reserved == channels) {
        int sorted;
        do {
            sorted = 1;
            for (i = 0; i < reserved - 1; ++i) {
                if (sndvoicereserved[i] > sndvoicereserved[i + 1]) {
                    int t = sndvoicereserved[i];
                    sndvoicereserved[i] = sndvoicereserved[i + 1];
                    sndvoicereserved[i + 1] = t;
                    sorted = 0;
                }
            }
        } while (!sorted);

        *handle = lasthandle | sndvoicereserved[0];
        result = sndvoicereserved[0];
        for (i = 0; i < reserved; ++i) {
            entry = &sndgs.voices[sndvoicereserved[i]];
            int previous = entry->handle;
            if (entry->state) {
                if (previous < 0)
                    previous = sndgs.voices[entry->master].handle;
                SNDstop(previous);
            }
            entry->state = 1;
            entry->tick = sndgs.tick;
            entry->priority = priority;
        }
        sndgs.voices[sndvoicereserved[0]].handle = *handle;
        sndgs.voices[sndvoicereserved[0]].channels[0] = sndvoicereserved[0];
        sndgs.voices[sndvoicereserved[0]].master = -1;
        for (i = 1; i < reserved; ++i) {
            sndgs.voices[sndvoicereserved[0]].channels[i] = sndvoicereserved[i];
            sndgs.voices[sndvoicereserved[i]].handle = -1;
            sndgs.voices[sndvoicereserved[i]].master = sndvoicereserved[0];
        }
    }
    return result;
}
