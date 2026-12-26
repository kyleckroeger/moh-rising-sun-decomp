// Adapted from the Frontline reconstruction of sresopat.c (CC0).
// See docs/research/frontline-batch.md for attribution and GR8E69 evidence.
#include "SNDBank.h"

struct TAGGEDPATCH;

int SNDI_parsetimbre(void**, SNDIPATCHHEADER*);
int SNDPLATFORM_asyncresolvetimbre(SNDIPATCHHEADER*, char*, int*);
void SNDBANKI_userdatacallback(SNDIPATCHHEADER*, int);

int SNDBANKI_asyncresolvepatch(int mask, TAGGEDPATCH* patch, char* buffer, int* status) {
    void* p = patch;
    SNDIPATCHHEADER header;
    int more;

    p = (char*)p + 4;
    do {
        more = SNDI_parsetimbre(&p, &header);
        if (header.rendermode & mask) {
            SNDPLATFORM_asyncresolvetimbre(&header, buffer, status);
            SNDBANKI_userdatacallback(&header, 0);
        }
    } while (more);
    return 0;
}
