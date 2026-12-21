// AI-assisted reconstruction with reference to kyleckroeger's Frontline sfxrevc.c (CC0).
// GR8E69 evidence and provenance in docs/research/frontline-mixer.md.
// Rising Sun reads per-output module and connection lists from a 56-byte
// header, independently of the fixed reverb entries used by Frontline.
#include "SoundReverb.h"

extern "C" {
void SNDI_memcpy(void*, const void*, int);
void MIX_restorereverb();
void SNDMIXI_modlapifxadd(int);
}
extern int SNDMIXfxv2inited;
extern int lastoutputchannels;

extern "C" void MIX_initreverb(int rate, void *data) {
    unsigned char *p = (unsigned char*)data + sizeof(MIXFXHEADERVIEW);
    MIX_restorereverb();
    SNDMIXfxv2inited = 1;
    SNDI_memcpy(&filehead, data, sizeof(filehead));

    int layout = sndmix.outputs - 1;
    if (SNDI_getb(&filehead.filters[layout], 4)) {
        validstructoutputs = sndmix.outputs;
    } else {
        // This format assumes a populated layout at or below the requested count.
        while (!SNDI_getb(&filehead.filters[layout], 4))
            --layout;
        validstructoutputs = layout + 1;
    }
    lastoutputchannels = validstructoutputs;
    for (int i = 0; i < layout; ++i) {
        int count = SNDI_getb(&filehead.filters[i], 4);
        for (int j = 0; j < count; ++j)
            p += filtermodsizetable[*p];
        p += 12 * SNDI_getb(&filehead.connections[i], 4);
    }
    modlist = p;
    int count = SNDI_getb(&filehead.filters[layout], 4);
    for (int j = 0; j < count; ++j)
        p += filtermodsizetable[*p];
    conlist = p;

    SNDMIXI_initfx(rate, data);
    sndmix.reverb = SNDMIXI_modlapifxadd;
    sndmix.reverbflag = 1;
}
