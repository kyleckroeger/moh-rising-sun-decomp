// The voice allocator (salloc.c). SNDVOICEI_alloc reserves count voices in [low, high): free voices first, oldest
// first, then by stealing voices of a lower priority (equal priority only when sndgs.opts.stealEqual allows it). The
// reserved voices are sorted, the busy ones stopped, and linked into a group whose first voice holds the new handle.
// SNDVOICEI_free releases a voice, and SNDVOICEI_get maps a sound handle to its voice.
#include "SNDGlobals.h"

extern "C" {
short sndvoicereserved[6];
SNDGSVIEW sndgs;
}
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
            if (!entry->state && !SNDVOICEI_isreserved(voice, reserved) && entry->starttime < oldest) {
                oldest = entry->starttime;
                best = voice;
            }
        }
        if (best >= 0)
            sndvoicereserved[reserved++] = best;
    }

    // Then consider stealing the lowest priority, breaking ties by age.
    for (i = reserved; i < channels; ++i) {
        int limit = priority;
        if (!sndgs.opts.stealEqual)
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
                oldest = entry->starttime;
                best = voice;
            } else if (entry->priority == limit && entry->starttime < oldest) {
                oldest = entry->starttime;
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
            entry->starttime = sndgs.ticks;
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

static inline void ClearVoice(SNDVOICEVIEW* entry) {
    entry->state = 0;
    entry->patchKey = 0;
    entry->lastOfPatch = 0;
    entry->starttime = sndgs.ticks;
}

void SNDVOICEI_free(int voice) {
    SNDVOICEVIEW *entry = &sndgs.voices[voice];
    int count = 0;
    int last = -1;
    int patch = entry->patchKey;
    // A multi-voice patch carries one last marker set by SNDBANKI_playpatch.
    if (patch) {
        for (int i = 0; i < sndgs.voiceCount; ++i) {
            entry = &sndgs.voices[i];
            if (entry->patchKey == patch && entry->handle >= 0 && entry->state) {
                ++count;
                if (entry->lastOfPatch)
                    last = i;
            }
        }
        entry = &sndgs.voices[voice];
        if (count == 1) {
            ClearVoice(entry);
        } else if (sndgs.voices[last].state == 2 && voice != last && count == 2) {
            ClearVoice(entry);
            sndgs.voices[last].state = 0;
            sndgs.voices[last].patchKey = 0;
            sndgs.voices[last].lastOfPatch = 0;
            sndgs.voices[last].starttime = sndgs.ticks;
        } else if (sndgs.voices[last].state == 1 && voice == last) {
            sndgs.voices[last].state = 2;
        } else {
            ClearVoice(entry);
        }
    } else {
        ClearVoice(entry);
    }
}

// The low byte names the voice. The remaining bits distinguish successive owners.
int SNDVOICEI_get(int handle) {
    if (handle < 0)
        return -8;
    int voice = handle & 0xff;
    if (voice >= sndgs.voiceCount)
        return -8;
    SNDVOICEVIEW *entry = &sndgs.voices[voice];
    if (!entry->state || entry->handle != handle)
        voice = -8;
    return voice;
}
