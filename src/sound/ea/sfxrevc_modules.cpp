// Adapted from Frontline src/ea/sfxrevc.c (CC0) with Codex.
// Rising Sun module and connection handling from GR8E69.
// See docs/research/audio-exact.md.
#include "SoundReverb.h"

struct SNDFXVIEW {
    float wet[480];
    int calls;
};

extern "C" {
void* memset(void*, int, unsigned long);
extern SNDFXVIEW sndfx;
}
struct SFILTER;
extern "C" int SFILTER_connect(SFILTER*, SFILTER*, int, int);
int remap(int, int, int);
void* SNDMEMI_allocz(int);

extern MIXFXHEADERVIEW* pheaderinfo;
extern int filtersizetable[10];
extern unsigned char *plisthead, *pconhead;
extern SFILTER **pfilterlist, **phead;
extern int FXfilterindex;

struct SRCSTATE;
int SFILTER_createSOURCE(SRCSTATE*);
struct LPFRCSTATE;
int SFILTER_createLPFRC(LPFRCSTATE*);
void SFILTER_modifyLPFRC(LPFRCSTATE*, int*);
struct LPFSTATE;
int SFILTER_createLPFFIR8(LPFSTATE*);
void SFILTER_modifyLPFFIR8(LPFSTATE*, int*);
struct HPFSTATE;
int SFILTER_createHPFFIR8(HPFSTATE*);
void SFILTER_modifyHPFFIR8(HPFSTATE*, int*);
struct BPFSTATE;
int SFILTER_createBPFFIR8(BPFSTATE*);
void SFILTER_modifyBPFFIR8(BPFSTATE*, int*);
struct RESONSTATE;
int SFILTER_createRESON(RESONSTATE*);
void SFILTER_modifyRESON(RESONSTATE*, int*);
struct AMPLFSTATE;
int SFILTER_createAMPLF(AMPLFSTATE*);
void SFILTER_modifyAMPLF(AMPLFSTATE*, int*);
struct ECHOSTATE;
int SFILTER_createECHO(ECHOSTATE*);
void SFILTER_modifyECHO(ECHOSTATE*, int*);
struct MIXERSTATE;
int SFILTER_createMIX(MIXERSTATE*);
struct SPLITSTATE;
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
    count = SNDI_getb(&pheaderinfo->filters[last], 4);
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
    for (i = 0; i < SNDI_getb(&pheaderinfo->connections[last], 4); i++) {
        SFILTER* source = pfilterlist[SNDI_getb(connection, 4)];
        SFILTER* destination = pfilterlist[SNDI_getb(connection + 4, 4)];
        SFILTER_connect(source, destination, connection[8], connection[9]);
        connection += 12;
    }
    sndfx.calls = 3000;
    memset(sndfx.wet, 0, 160 * sizeof(float));
    // The selected module list is expected to contain a source stage.
    module = plisthead;
    FXfilterindex = 0;
    while (*module) {
        module += filtermodsizetable[*module];
        ++FXfilterindex;
    }
}
