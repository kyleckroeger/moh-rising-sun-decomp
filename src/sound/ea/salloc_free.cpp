// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundGlobals.h"

#if defined(DECOMP_COMPARE)
static inline void ClearVoice(SNDVOICEVIEW* entry) {
    entry->state = 0;
    entry->patch = 0;
    entry->last = 0;
    entry->tick = sndgs.tick;
}

void SNDVOICEI_free(int voice) {
    SNDVOICEVIEW *entry = &sndgs.voices[voice];
    int count = 0;
    int last = -1;
    int patch = entry->patch;
    // A multi-voice patch carries one last marker set by SNDBANKI_playpatch.
    if (patch) {
        for (int i = 0; i < sndgs.voicecount; ++i) {
            entry = &sndgs.voices[i];
            if (entry->patch == patch && entry->handle >= 0 && entry->state) {
                ++count;
                if (entry->last)
                    last = i;
            }
        }
        entry = &sndgs.voices[voice];
        if (count == 1) {
            ClearVoice(entry);
        } else if (sndgs.voices[last].state == 2 && voice != last && count == 2) {
            ClearVoice(entry);
            sndgs.voices[last].state = 0;
            sndgs.voices[last].patch = 0;
            sndgs.voices[last].last = 0;
            sndgs.voices[last].tick = sndgs.tick;
        } else if (sndgs.voices[last].state == 1 && voice == last) {
            sndgs.voices[last].state = 2;
        } else {
            ClearVoice(entry);
        }
    } else {
        ClearVoice(entry);
    }
}
#endif
