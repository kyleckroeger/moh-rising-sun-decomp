// SNDSTRM_modifyhold: change how long a queued stream request is held.
#include "SNDStream.h"

extern "C" {
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
}

extern "C" int SNDSTRM_modifyhold(int request, int hold) {
    int result = -8;
    SNDSTREAMREQUEST* entry;

    SNDSYS_entercritical();
    entry = SNDSTRMI_getrequestptr(request);
    if (entry) {
        entry->hold = (short)hold;
        result = 0;
    }
    SNDSYS_leavecritical();
    return result;
}
