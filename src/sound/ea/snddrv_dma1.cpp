// AX voice release, DMA slot allocation and DMA completion in snddrv.c.
#include "SoundGlobals.h"
#include "SoundDriverDMA.h"

extern "C" void AXFreeVoice(_AXVPB*);
void SNDVOICEI_free(int);
void SNDDRV_DSPMixerReleaseChannel(_AXVPB*);

void SNDDRV_freeaxvoice(int channel, int mode) {
    SNDVOICEVIEW* entry = &sndgs.voices[channel];
    SNDDRVVOICE* drv = &snddrv.voices[channel];
    _AXVPB* axvoice = drv->axvoice;

    SNDDRV_DSPMixerReleaseChannel(axvoice);
    drv->field08 = -1;
    if (entry->state)
        SNDVOICEI_free(channel);
    if (mode == 0) {
        if (axvoice) {
            AXFreeVoice(axvoice);
            drv->axvoice = 0;
        }
    } else if (mode == 2) {
        if (!drv->field15 && axvoice) {
            drv->active = 1;
            snddrv.activevoices++;
        }
    } else if (mode == 1) {
        if (drv->active == 1) {
            drv->active = 0;
            snddrv.activevoices--;
        }
        drv->axvoice = 0;
    }
    if (!drv->field15)
        drv->field15 = 1;
}

struct SNDDMAREQVIEW {
    char field0[4];
    int id;
};

int SNDDRV_dmaslotenter(int id) {
    int level = OSDisableInterrupts();
    int i;

    for (i = 0; i < 64; i++) {
        if (snddrv.dma[i].id == -1)
            break;
    }
    snddrv.dma[i].id = id;
    OSRestoreInterrupts(level);
    return i;
}

void SNDDRV_dmcallback(unsigned long request) {
    int i;

    snddrv.lastdma = ((SNDDMAREQVIEW*)request)->id;
    for (i = 0; i < 64; i++) {
        if (snddrv.dma[i].id == ((SNDDMAREQVIEW*)request)->id) {
            snddrv.dma[i].id = -1;
            return;
        }
    }
}
