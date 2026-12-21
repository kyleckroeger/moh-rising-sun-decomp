// AI-assisted reconstruction of request resubmission in snddrv.c.
#include "SoundDriverDMA.h"

int SNDDRV_dmapost(unsigned long priority, void* source, void* dest, unsigned long length, int slot);

void SNDDRV_restoredma(int id) {
    int level = OSDisableInterrupts();
    int i;

    for (i = 0; i < 64; i++) {
        if (snddrv.dma[i].id == id) {
            ARQRemoveRequest(&snddrv.dma[i].request);
            SNDDRV_dmapost(snddrv.dma[i].priority, (void*)snddrv.dma[i].source, (void*)snddrv.dma[i].dest, snddrv.dma[i].length, i);
        }
    }
    OSRestoreInterrupts(level);
}
