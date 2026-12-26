// SNDSTRM_requeststatus: a queued request's state (0 idle, 1 queued, 2 playing, 3 unknown) and its
// positions in milliseconds.
// Adapted from the Frontline decompilation (CC0); see docs/research/frontline-audio.md.
#include "SNDStream.h"

SINT64 iSNDmulu64(unsigned int, unsigned int);
unsigned int iSNDdivu64(SINT64, int);

extern "C" int SNDSTRM_requeststatus(int request, SNDSTREAMREQUESTSTATUS* status) {
    SNDSTREAMCHANNEL* record;
    SNDSTREAMREQUEST* entry;
    unsigned int rate;

    status->state = 0;
    status->played = 0;
    status->remaining = 0;
    status->buffered = 0;
    if (request < 0)
        return -8;
    record = SNDSTRMI_getstreamptr(request & 0xff);
    if (!record)
        return -8;
    entry = SNDSTRMI_getrequestptr(request);
    if (entry) {
        if (entry->started == 0) {
            status->state = 0;
        } else {
            if (record->active.head == entry) {
                status->state = 2;
                rate = record->format.rate;
            } else {
                status->state = 1;
                rate = record->newFormat.rate;
            }
            status->played = iSNDdivu64(iSNDmulu64(entry->done, 1000), rate);
            status->remaining = iSNDdivu64(iSNDmulu64(entry->total - entry->done, 1000), rate);
            status->buffered = entry->left * 1000 / rate;
        }
    } else {
        status->state = 3;
    }
    return 0;
}
