// AI-assisted GR8E69 reconstruction. See docs/research/ea-audio-service.md.
#include "SoundGlobals.h"
#include "SoundBankAsync.h"

struct SNDBANKSLOT {
    SndBankHeaderView* header;
    char* samples;
    unsigned char loading;
};

struct TAGGEDPATCH;
int SNDBANKI_asyncresolvepatch(int, TAGGEDPATCH*, char*, int*);
void SNDBANKI_asynccompletereads();
void SNDBANKI_asynccompletedownload();
void SNDBANKI_asyncservice();
void iSNDserverremoveclient(void (*)());
extern "C" {
int FILESYS_close(int, int, void*);
int FILESYS_opstatus(int);
int FILESYS_completeop(int);
}

void SNDBANKI_abortload() {
    SNDBANKI_asynccompletereads();
    SNDBANKI_asynccompletedownload();
    if (sndbas.load->completed < sndbas.load->issued ||
        sndbas.load->downloadBase < sndbas.load->downloaded)
        return;
    if (sndbas.load->opened) {
        if (!sndbas.load->closeOp)
            sndbas.load->closeOp = FILESYS_close(sndbas.load->file, sndbas.priority, 0);
        if (sndbas.load->closeOp) {
            if (FILESYS_opstatus(sndbas.load->closeOp) != 1)
                return;
            FILESYS_completeop(sndbas.load->closeOp);
        }
    }
    if (sndbas.load->state)
        iSNDserverremoveclient(SNDBANKI_asyncservice);
    sndgs.banks[sndbas.load->bank].header = 0;
    sndgs.banks[sndbas.load->bank].loading = 0;
    sndbas.load = 0;
}

void SNDBANKI_asyncresolve() {
    SNDBANKSLOT* slot = &sndgs.banks[sndbas.load->bank];
    SndBankHeaderView* header = sndbas.load->header;
    int resolved = 0;
    int i = 0;
    slot->header = header;
    slot->samples = sndbas.load->dest;
    if (header->datasize) {
        resolved = 0;
        for (; i < header->count; ++i) {
            if (header->patches[i]) {
                char* patch = (char*)&header->patches[i] + header->patches[i];
                SNDBANKI_asyncresolvepatch(512, (TAGGEDPATCH*)patch, slot->samples, &resolved);
            }
        }
    }
    slot->loading = 0;
}
