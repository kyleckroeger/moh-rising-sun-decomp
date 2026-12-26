// SNDSTRM_status: a stream's state, current request and buffered time (ms, from the packet player
// or, when that is empty, the file stream).
// Adapted from the Frontline decompilation (CC0); see docs/research/frontline-audio.md.
#include "SNDStream.h"

extern "C" {
unsigned int SNDPKTPLAY_framesoutstanding(int);
unsigned int STREAM_gettable(int);
}

extern "C" int SNDSTRM_status(int stream, SNDSTREAMSTATUS* status) {
    SNDSTREAMCHANNEL* record;
    SNDSTREAMREQUEST* request;

    status->buffered = 0;
    status->request = 0;
    status->requests = 0;
    record = SNDSTRMI_getstreamptr(stream);
    if (!record)
        return -8;
    status->requests = record->active.count;
    if (status->requests) {
        request = (SNDSTREAMREQUEST*)record->active.head;
        status->request = request->handle;
        if (record->format.rate) {
            status->buffered = SNDPKTPLAY_framesoutstanding(record->player) * 1000 / record->format.rate;
            if (status->buffered == 0) {
                request = SNDSTRMI_getrequestptr(status->request);

                if (request->rate) {
                    unsigned int available = STREAM_gettable(record->handle);

                    if (available > 4000000)
                        available = 4000000;
                    status->buffered = available * 1000 / request->rate;
                }
            }
        }
    }
    return 0;
}
