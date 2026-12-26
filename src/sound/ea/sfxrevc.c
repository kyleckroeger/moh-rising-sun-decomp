// The effect send of EA's software mixer (sfxrevc.c): a version 10 effect file lists, for each number of output channels, its
// filter modules and how they connect. MIX_initreverb picks the lists for the mixer's outputs, SNDMIXI_initfx builds the
// filters, and SNDMIXI_modlapifxadd pulls a block through them into the outputs. The functions and globals are named by the
// symbols; the views and what the indices of the two tables mean are inferred.
// AI-assisted reconstruction from GR8E69. Adapted from the Frontline decompilation's src/ea/sfxrevc.c (CC0); see
// docs/research/audio-exact.md and docs/research/frontline-mixer.md.
#include "SNDMixer.h"

extern "C" {
void SNDI_memcpy(void*, const void*, int);
void* memset(void*, int, unsigned long);
void MIX_restorereverb();
int SFILTER_connect(SFILTER*, SFILTER*, int, int);
}
int SNDI_getb(void*, int);
void* SNDMEMI_allocz(int);
void SNDMEMI_free(void*);
void SFILTER_initSOURCE(SRCSTATE*, void*);

MIXFXFILTHEADER* pheaderinfo;
SFILTER** pfilterlist;
SFILTER** phead;
unsigned char* plisthead;
unsigned char* pconhead;
int lastoutputchannels;
int validstructoutputs;
SNDFX sndfx;
MIXFXFILTHEADER filehead;
unsigned char* modlist;
unsigned char* conlist;
static int FXfilterindex;                   // the source stage's index in pfilterlist

// The outputs that get a copy of an output's stage, or -1. Indexed by the effect's outputs, the mixer's outputs (both less
// one), and the output.
static signed char tablecopyto[6][6][6][6] = {
    {
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, 2, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, 2, 3, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, 2, 3, 4, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, 2, 3, 4, 5, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
    },
    {
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {3, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, 2, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {4, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, 2, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {4, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
    },
    {
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {3, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {2, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {4, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {2, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {4, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
    },
    {
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
    },
    {
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
    },
    {
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
    },
};

// The output channel (from 1) of an effect's channel, or 0. Indexed like tablecopyto, each less one.
static unsigned char mapchannel[6][6][6] = {
    {{1, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0}},
    {{0, 0, 0, 0, 0, 0}, {1, 2, 0, 0, 0, 0}, {1, 3, 0, 0, 0, 0}, {1, 3, 0, 0, 0, 0}, {1, 4, 0, 0, 0, 0}, {1, 4, 0, 0, 0, 0}},
    {{0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {1, 2, 3, 0, 0, 0}, {1, 0, 3, 0, 0, 0}, {2, 1, 4, 0, 0, 0}, {2, 1, 4, 0, 0, 0}},
    {{0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 3, 4, 5, 0, 0}, {1, 3, 4, 5, 0, 0}},
    {{0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {1, 2, 3, 4, 5, 0}, {1, 2, 3, 4, 5, 0}},
    {{0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {1, 2, 3, 4, 5, 6}},
};

// The size of each module type's filter stage, and of its record in the effect file.
static int filtersizetable[10] = {32, 40, 88, 88, 88, 64, 32, 52, 36, 40};
static int filtermodsizetable[10] = {4, 8, 4, 4, 8, 8, 4, 8, 4, 4};
static int SNDMIXfxv2inited = 0;

extern "C" float* MIX_getwetbuffer(void) {
    return sndfx.samples;
}

int remap(int a, int b, int c) {
    return mapchannel[a - 1][b - 1][c - 1];
}

/* Runs the effect for a block: each output's last stage once, its result added to that output and to the outputs that
   tablecopyto lists for it. */
extern "C" void SNDMIXI_modlapifxadd(int count) {
    int done[6] = {0, 0, 0, 0, 0, 0};
    sndfx.idle++;
    float* dry = sndmix.alignedWork[0];
    float* wet = sndmix.alignedWork[1];
    int filters = SNDI_getb(&pheaderinfo->filtercount[validstructoutputs - 1], 4);
    if (filters)
        SFILTER_initSOURCE((SRCSTATE*)pfilterlist[FXfilterindex], sndfx.samples);
    if (filters) {
        for (int i = 0; i < sndmix.outputs; i++) {
            if (done[i] == 0 && phead[i + 1]) {
                phead[i + 1]->process(phead[i + 1], count, dry, wet, i + 1);
                sndmix.scalemix(count, 1.0f, wet, sndmix.alignedMix[i]);
                done[i] = 1;
                int j;
                signed char* copyto = tablecopyto[validstructoutputs - 1][sndmix.outputs - 1][i];
                for (j = 0; j < sndmix.outputs; copyto++, j++) {
                    if (*copyto >= 0) {
                        sndmix.scalemix(count, 1.0f, wet, sndmix.alignedMix[*copyto]);
                        done[*copyto] = 1;
                    }
                }
            }
        }
    }
    memset(sndfx.samples, 0, count * 4);
}

/* Restores and frees every filter of the loaded effect, and its lists. */
void SNDMIXI_restorefx2() {
    if (SNDMIXfxv2inited) {
        int count = SNDI_getb(&pheaderinfo->filtercount[lastoutputchannels - 1], 4);
        int i;

        if (count) {
            for (i = 0; i < count; i++) {
                if (pfilterlist[i]->restore) {
                    pfilterlist[i]->restore(pfilterlist[i]);
                    pfilterlist[i]->restore = 0;
                }
                if (pfilterlist[i]) {
                    SNDMEMI_free(pfilterlist[i]);
                    pfilterlist[i] = 0;
                }
            }
        }
        if (pfilterlist) {
            SNDMEMI_free(pfilterlist);
            pfilterlist = 0;
        }
        for (i = 0; i < 6; i++) {
            if (phead[i])
                phead[i] = 0;
        }
        if (phead) {
            SNDMEMI_free(phead);
            phead = 0;
        }
        modlist = 0;
        conlist = 0;
        pconhead = 0;
        plisthead = 0;
        SNDMIXfxv2inited = 0;
        memset(sndfx.samples, 0, 160 * sizeof(float));
    }
}

int SFILTER_createSOURCE(SRCSTATE*);
int SFILTER_createLPFRC(LPFRCSTATE*);
void SFILTER_modifyLPFRC(LPFRCSTATE*, int*);
int SFILTER_createLPFFIR8(LPFSTATE*);
void SFILTER_modifyLPFFIR8(LPFSTATE*, int*);
int SFILTER_createHPFFIR8(HPFSTATE*);
void SFILTER_modifyHPFFIR8(HPFSTATE*, int*);
int SFILTER_createBPFFIR8(BPFSTATE*);
void SFILTER_modifyBPFFIR8(BPFSTATE*, int*);
int SFILTER_createRESON(RESONSTATE*);
void SFILTER_modifyRESON(RESONSTATE*, int*);
int SFILTER_createAMPLF(AMPLFSTATE*);
void SFILTER_modifyAMPLF(AMPLFSTATE*, int*);
int SFILTER_createECHO(ECHOSTATE*);
void SFILTER_modifyECHO(ECHOSTATE*, int*);
int SFILTER_createMIX(MIXERSTATE*);
int SFILTER_createSPLIT(SPLITSTATE*);

void SNDMIXI_initfx(int rate, void*) {
    unsigned char* module;
    unsigned char* connection;
    int params[4];
    int last;
    int count;
    int i;

    pheaderinfo = &filehead;
    phead = (SFILTER**)SNDMEMI_allocz(7 * sizeof(SFILTER*));
    memset(phead, 0, 7 * sizeof(SFILTER*));
    last = validstructoutputs - 1;
    plisthead = modlist;
    pconhead = conlist;
    count = SNDI_getb(&pheaderinfo->filtercount[last], 4);
    pfilterlist = (SFILTER**)SNDMEMI_allocz(count * sizeof(SFILTER*));
    module = plisthead;
    for (i = 0; i < count; i++) {
        pfilterlist[i] = (SFILTER*)SNDMEMI_allocz(filtersizetable[*module]);
        memset(pfilterlist[i], 0, filtersizetable[*module]);
        memset(params, 0, 16);
        switch (*module) {
        case 0:
            SFILTER_createSOURCE((SRCSTATE*)pfilterlist[i]);
            break;
        case 1: {
            LPFRCSTATE* filter = (LPFRCSTATE*)pfilterlist[i];
            params[0] = SNDI_getb(module + 4, 2) << 8;
            params[1] = rate << 8;
            params[2] = SNDI_getb(module + 6, 2);
            SFILTER_createLPFRC(filter);
            SFILTER_modifyLPFRC(filter, params);
            break;
        }
        case 2: {
            LPFSTATE* filter = (LPFSTATE*)pfilterlist[i];
            params[0] = SNDI_getb(module + 2, 2) << 8;
            params[1] = rate << 8;
            SFILTER_createLPFFIR8(filter);
            SFILTER_modifyLPFFIR8(filter, params);
            break;
        }
        case 3: {
            HPFSTATE* filter = (HPFSTATE*)pfilterlist[i];
            params[0] = SNDI_getb(module + 2, 2) << 8;
            params[1] = rate << 8;
            SFILTER_createHPFFIR8(filter);
            SFILTER_modifyHPFFIR8(filter, params);
            break;
        }
        case 4: {
            BPFSTATE* filter = (BPFSTATE*)pfilterlist[i];
            params[0] = SNDI_getb(module + 4, 2) << 8;
            params[1] = SNDI_getb(module + 6, 2) << 8;
            params[2] = rate << 8;
            SFILTER_createBPFFIR8(filter);
            SFILTER_modifyBPFFIR8(filter, params);
            break;
        }
        case 5: {
            RESONSTATE* filter = (RESONSTATE*)pfilterlist[i];
            params[0] = SNDI_getb(module + 2, 2) << 8;
            params[1] = rate << 8;
            params[2] = SNDI_getb(module + 4, 2) << 8;
            params[3] = SNDI_getb(module + 6, 2);
            SFILTER_createRESON(filter);
            SFILTER_modifyRESON(filter, params);
            break;
        }
        case 6: {
            AMPLFSTATE* filter = (AMPLFSTATE*)pfilterlist[i];
            params[0] = SNDI_getb(module + 2, 2);
            SFILTER_createAMPLF(filter);
            SFILTER_modifyAMPLF(filter, params);
            break;
        }
        case 7: {
            ECHOSTATE* filter = (ECHOSTATE*)pfilterlist[i];
            params[0] = SNDI_getb(module + 2, 2);
            params[1] = rate << 8;
            params[2] = SNDI_getb(module + 4, 2) << 8;
            SFILTER_createECHO(filter);
            SFILTER_modifyECHO(filter, params);
            break;
        }
        case 8:
            SFILTER_createMIX((MIXERSTATE*)pfilterlist[i]);
            break;
        case 9:
            SFILTER_createSPLIT((SPLITSTATE*)pfilterlist[i]);
            break;
        }
        int output = module[1];
        if (output) {
            if (*module == 9 && pheaderinfo->version > 10) {
                phead[remap(validstructoutputs, sndmix.outputs, output & 15)] = pfilterlist[i];
                phead[remap(validstructoutputs, sndmix.outputs, (output >> 4) & 15)] = pfilterlist[i];
            } else {
                phead[remap(validstructoutputs, sndmix.outputs, module[1])] = pfilterlist[i];
            }
        }
        module += filtermodsizetable[*module];
    }
    connection = pconhead;
    for (i = 0; i < SNDI_getb(&pheaderinfo->entrycount[last], 4); i++) {
        SFILTER* source = pfilterlist[SNDI_getb(connection, 4)];
        SFILTER* destination = pfilterlist[SNDI_getb(connection + 4, 4)];
        SFILTER_connect(source, destination, connection[8], connection[9]);
        connection += 12;
    }
    sndfx.idle = 3000;
    memset(sndfx.samples, 0, 160 * sizeof(float));
    // The selected module list is expected to contain a source stage.
    module = plisthead;
    FXfilterindex = 0;
    while (*module) {
        module += filtermodsizetable[*module];
        ++FXfilterindex;
    }
}

extern "C" void MIX_initreverb(int rate, void *data) {
    unsigned char *p = (unsigned char*)data + sizeof(MIXFXFILTHEADER);
    MIX_restorereverb();
    SNDMIXfxv2inited = 1;
    SNDI_memcpy(&filehead, data, sizeof(filehead));

    int layout = sndmix.outputs - 1;
    if (SNDI_getb(&filehead.filtercount[layout], 4)) {
        validstructoutputs = sndmix.outputs;
    } else {
        // This format assumes a populated layout at or below the requested count.
        while (!SNDI_getb(&filehead.filtercount[layout], 4))
            --layout;
        validstructoutputs = layout + 1;
    }
    lastoutputchannels = validstructoutputs;
    for (int i = 0; i < layout; ++i) {
        int count = SNDI_getb(&filehead.filtercount[i], 4);
        for (int j = 0; j < count; ++j)
            p += filtermodsizetable[*p];
        p += 12 * SNDI_getb(&filehead.entrycount[i], 4);
    }
    modlist = p;
    int count = SNDI_getb(&filehead.filtercount[layout], 4);
    for (int j = 0; j < count; ++j)
        p += filtermodsizetable[*p];
    conlist = p;

    SNDMIXI_initfx(rate, data);
    sndmix.effect = SNDMIXI_modlapifxadd;
    sndmix.effects[0] = 1;
}

extern "C" void MIX_restorereverb() {
    sndmix.effect = 0;
    SNDMIXI_restorefx2();
    sndmix.effects[0] = 0;
}
