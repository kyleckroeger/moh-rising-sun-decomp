// AI-assisted GR8E69 reconstruction. See docs/Sound.md.
#include "SoundGlobals.h"
#include "SoundDriverDMA.h"

#if defined(DECOMP_COMPARE)
int SNDDRV_dmaslotenter(int);

// Restoring a request reuses the slot's id and saved parameters.
int SNDDRV_dmapost(unsigned long priority, void* source, void* dest, unsigned long length, int reuse) {
    int level = OSDisableInterrupts();
    int id, slot;
    if (reuse == -1) {
        slot = SNDDRV_dmaslotenter(snddrv.requests);
        id = snddrv.requests;
        snddrv.dma[slot].priority = priority;
        snddrv.dma[slot].source = (unsigned int)source;
        snddrv.dma[slot].dest = (unsigned int)dest;
        snddrv.dma[slot].length = (length + 31) & ~31;
        snddrv.dma[slot].time = sndgs.tick;
    } else {
        slot = reuse;
        id = snddrv.dma[slot].id;
    }
    ARQPostRequest(&snddrv.dma[slot].request, id, 0, priority, (unsigned int)source,
                   (unsigned int)dest, (length + 31) & ~31, SNDDRV_dmcallback);
    OSRestoreInterrupts(level);
    return snddrv.requests++;
}
#endif
