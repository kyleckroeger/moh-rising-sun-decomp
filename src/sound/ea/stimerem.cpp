// SNDtimeremaining (stimerem.c), adapted from the Frontline reconstruction, where it is in sover.c (CC0).
// See docs/research/frontline-batch.md for attribution and GR8E69 evidence.
#include "SNDGlobals.h"

int SNDVOICEI_get(int);
int iSNDpatchkey(int, int*);
int SNDPLATFORM_getcurframe(int);

// Return the longest remaining voice time in hundredths of a second.
// An unavailable frame is skipped. Very low pitch saturates the result.
extern "C" int SNDtimeremaining(int handle) {
    int voice;
    int result;
    int key;
    result = -7;
    voice = SNDVOICEI_get(handle);
    if (voice >= 0) {
        key = -1;
        while (iSNDpatchkey(voice, &key)) {
            SNDVOICEVIEW* record = &sndgs.voices[key];
            int frame;

            if (record->loopEnd > 0)
                frame = -7;
            else
                frame = SNDPLATFORM_getcurframe(key);
            if (frame >= 0) {
                int time = ((int)record->length - frame) * 100 / record->rate;

                if (record->outPitch > 16) {
                    time = (time << 12) / record->outPitch;
                    time = (time << 12) / record->timeMult;
                } else
                    time = 0x7fffffff;
                if (time > result)
                    result = time;
            }
        }
    }
    return result;
}
