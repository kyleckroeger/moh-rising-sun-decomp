// SNDI_patchtohdr (spat2hdr.c): converts a tagged patch into a sample format, attributes and description. A "GSTR"
// patch goes to SNDI_patchtohdrgen. Otherwise the three records are cleared and given their defaults, then the patch's
// tags are read: format, attribute bytes, copied data blocks, extra blocks, sample addresses, a loop table and per-channel
// pan offsets. Finally, from the last channel, the pan comes from the output layout's channel map plus its offset, the
// address is rebased on the bank for absolute or unflagged samples, and looped samples take their addresses from the
// loop table. SNDTAGINFO, TAGGEDPATCH, SNDSAMPLEFORMAT, SNDSAMPLEATTR and SNDSAMPLEDESC are named by the mangled symbols;
// the members and the tags' meanings are inferred from offsets.
#include "SNDTypes.h"
#include "SNDGlobals.h"

extern "C" void* memset(void*, int, unsigned long);

void* SNDMEMI_allocz(int);
void SNDI_patchtohdrgen(void*, Sndgendef::GENTAGGEDPATCH*, SNDSAMPLEFORMAT*, SNDSAMPLEATTR*, SNDSAMPLEDESC*);

void SNDI_patchtohdr(void* bank, TAGGEDPATCH* patch, SNDSAMPLEFORMAT* format, SNDSAMPLEATTR* attr, SNDSAMPLEDESC* desc, unsigned char* generic) {
    SNDTAGINFO info;
    int offsets[6] = {0};
    int extra = 0;
    unsigned int flags = 512;
    int* loop = 0;
    int i;
    unsigned char* id = (unsigned char*)patch;

    memset(format, 0, 4);
    memset(attr, 0, 104);
    memset(desc, 0, 28);
    if (!(id[0] == 'P' && id[1] == 'T') && id[0] == 'G' && id[1] == 'S' && id[2] == 'T' && id[3] == 'R') {
        SNDI_patchtohdrgen(0, (Sndgendef::GENTAGGEDPATCH*)patch, format, attr, desc);
        if (generic)
            *generic = 1;
        return;
    }
    if (generic)
        *generic = 0;
    SND_attrsetdef(attr);
    info.p = (unsigned char*)patch + 4;
    format->rate = 24000;
    format->channels = 1;
    format->type = 7;
    desc->frames = 0;
    while (SNDI_gettag(&info)) {
        if (info.tag == 160)
            format->type = info.value;
        else if (info.tag == 156)
            offsets[0] = info.value;
        else if (info.tag == 157)
            offsets[1] = info.value;
        else if (info.tag == 158)
            offsets[2] = info.value;
        else if (info.tag == 159)
            offsets[3] = info.value;
        else if (info.tag == 166)
            offsets[4] = info.value;
        else if (info.tag == 167)
            offsets[5] = info.value;
        else if (info.tag == 152) {
            attr->stretch[0] = SNDMEMI_allocz(info.length);
            SNDI_memcpy(attr->stretch[0], info.data, info.length);
            attr->stretchSize[0] = info.length;
        }
        else if (info.tag == 153) {
            attr->stretch[1] = SNDMEMI_allocz(info.length);
            SNDI_memcpy(attr->stretch[1], info.data, info.length);
            attr->stretchSize[1] = info.length;
        }
        else if (info.tag == 154) {
            attr->stretch[2] = SNDMEMI_allocz(info.length);
            SNDI_memcpy(attr->stretch[2], info.data, info.length);
            attr->stretchSize[2] = info.length;
        }
        else if (info.tag == 155) {
            attr->stretch[3] = SNDMEMI_allocz(info.length);
            SNDI_memcpy(attr->stretch[3], info.data, info.length);
            attr->stretchSize[3] = info.length;
        }
        else if (info.tag == 164) {
            attr->stretch[4] = SNDMEMI_allocz(info.length);
            SNDI_memcpy(attr->stretch[4], info.data, info.length);
            attr->stretchSize[4] = info.length;
        }
        else if (info.tag == 165) {
            attr->stretch[5] = SNDMEMI_allocz(info.length);
            SNDI_memcpy(attr->stretch[5], info.data, info.length);
            attr->stretchSize[5] = info.length;
        }
        else if (info.tag == 128)
            attr->codecVersion = info.value;
        else if (info.tag == 130)
            format->channels = info.value;
        else if (info.tag == 132)
            format->rate = info.value;
        else if (info.tag == 133)
            desc->frames = info.value;
        else if (info.tag == 138)
            loop = (int*)info.data;
        else if (info.tag == 19)
            attr->fxSend = info.value;
        else if (info.tag == 10)
            attr->wheelRange = info.value;
        else if (info.tag == 6)
            attr->priority = info.value;
        else if (info.tag == 140)
            flags = info.value;
        else if (info.tag == 136)
            desc->address[0] = info.value;
        else if (info.tag == 137)
            desc->address[1] = info.value;
        else if (info.tag == 148)
            desc->address[2] = info.value;
        else if (info.tag == 149)
            desc->address[3] = info.value;
        else if (info.tag == 162)
            desc->address[4] = info.value;
        else if (info.tag == 163)
            desc->address[5] = info.value;
        else if (info.tag == 20) {
            attr->userdata[extra] = info.data;
            attr->userdatasize[extra] = info.length;
            extra++;
        }
    }
    attr->rendermode = flags;
    for (i = format->channels - 1; i >= 0; i--) {
        if (sndgs.opts.speakers == 2 && format->channels == 2)
            offsets[i] = 0;
        attr->azimuths[i] = sndgs.pan[format->channels - 1][i] + offsets[i];
        if ((attr->rendermode & 20) != 0 || attr->rendermode == 0)
            desc->address[i] = (int)bank + desc->address[i];
        if ((attr->rendermode & 776) != 0 && loop) {
            if (i == 0)
                desc->address[i] = loop[0];
            else
                desc->address[i] = loop[0] + (desc->address[i] - desc->address[0]);
        }
    }
}
