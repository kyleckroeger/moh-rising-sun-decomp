// AI-assisted reconstruction from GR8E69 using the Frontline-derived tag
// handling in stpparse.cpp (CC0). See docs/research/audio-exact.md.
#include "SNDTypes.h"
#include "SNDGlobals.h"

extern "C" void* memset(void*, int, unsigned long);

void SNDI_patchtohdrgen(void *, Sndgendef::GENTAGGEDPATCH *patch,
                        SNDSAMPLEFORMAT *format, SNDSAMPLEATTR *attr, SNDSAMPLEDESC *desc) {
    int tagValue[43];
    unsigned char *tagData[43];
    int extValue[46];
    unsigned char *extData[46];
    SNDTAGINFO info;
    int extra = 0;
    int i;

    memset(format, 0, sizeof(*format));
    memset(attr, 0, sizeof(*attr));
    memset(desc, 0, sizeof(*desc));
    SND_attrsetdef(attr);
    info.p = (unsigned char *)patch + 8;
    for (i = 0; i < 43; ++i)
        tagData[i] = 0;
    for (i = 0; i < 46; ++i)
        extData[i] = 0;
    extValue[2] = 1;
    extValue[4] = 48000;
    extValue[5] = 0;
    extValue[32] = 10;

    while (SNDI_gettag(&info)) {
        if (info.tag < 43) {
            tagValue[info.tag] = info.value;
            tagData[info.tag] = info.data;
            if (info.tag == 20) {
                attr->userdata[extra] = info.data;
                attr->userdatasize[extra] = info.length;
                ++extra;
            }
        } else if (info.tag < 128 || info.tag >= 174) {
            if (info.tag != 254)
                continue;
            break;
        } else {
            extValue[info.tag - 128] = info.value;
            extData[info.tag - 128] = info.data;
        }
    }

    format->channels = extValue[2];
    format->type = extValue[32];
    format->rate = extValue[4];
    desc->frames = extValue[5];
    attr->rendermode = 4;
    attr->codecVersion = 3;
    for (i = 0; i < format->channels; ++i)
        attr->azimuths[i] = sndgs.pan[format->channels - 1][i];
}
