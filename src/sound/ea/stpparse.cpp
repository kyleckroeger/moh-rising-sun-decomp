// Adapted from Frontline src/ea/stpparse.c (CC0) with Codex. See docs/research/frontline-audio.md.
#include "SoundGlobals.h"
#include "SoundTimbre.h"

struct SNDTAGINFO {
    unsigned char* p;
    int tag;
    int value;
    unsigned char* data;
    unsigned int length;
};

int snddefaultenvelope[2] = {0x7fffffff, 0x7f};
int SNDI_gettag(SNDTAGINFO*);

int SNDI_parsetimbre(void** stream, SNDIPATCHHEADER* header) {
    int tagvalue[43];
    int tagdata[43];
    int extvalue[46];
    int extdata[46];
    int chan[6] = {0};
    SNDTAGINFO info;
    int i;
    int result;

    info.p = (unsigned char*)*stream;
    header->start = info.p;
    for (i = 0; i < 43; i++)
        tagdata[i] = 0;
    for (i = 0; i < 46; i++)
        extdata[i] = 0;
    for (i = 0; i < 6; i++) {
        header->stretch[i] = 0;
        header->stretchSize[i] = 0;
    }
    for (i = 0; i < 6; i++) {
        header->coefs[i] = 0;
        header->loopContext[i] = 0;
    }
    tagvalue[1] = 0;
    tagvalue[2] = 127;
    tagvalue[3] = 0;
    tagvalue[4] = 127;
    tagvalue[6] = 0;
    tagvalue[7] = 60;
    tagvalue[8] = -1;
    tagvalue[9] = 1;
    tagvalue[10] = 0;
    tagvalue[12] = 64;
    tagvalue[13] = 0;
    tagvalue[14] = 127;
    tagvalue[15] = 0;
    tagvalue[16] = 0;
    tagvalue[17] = 0;
    tagvalue[18] = 0;
    tagvalue[19] = 0;
    header->userdatacount = 0;
    tagvalue[23] = 0;
    tagvalue[25] = (int)snddefaultenvelope;
    tagvalue[26] = 0;
    tagvalue[38] = 0;
    tagvalue[39] = 0;
    tagvalue[40] = 0;
    tagvalue[41] = 0;
    tagvalue[42] = 0;
    tagvalue[28] = 127;
    tagvalue[29] = 0;
    tagvalue[30] = 0;
    tagvalue[31] = 0;
    tagvalue[32] = 0;
    tagvalue[33] = 0;
    tagvalue[34] = 0;
    tagvalue[35] = 0;
    tagvalue[36] = 0;
    tagvalue[37] = 1;
    extvalue[0] = 2;
    extvalue[2] = 1;
    extvalue[4] = 24000;
    extvalue[5] = 0;
    extvalue[6] = -1;
    extvalue[7] = -1;
    extvalue[8] = 0;
    extvalue[28] = 0;
    extvalue[9] = 0;
    extvalue[29] = 0;
    extvalue[20] = 0;
    extvalue[30] = 0;
    extvalue[21] = 0;
    extvalue[31] = 0;
    extvalue[34] = 0;
    extvalue[38] = 0;
    extvalue[35] = 0;
    extvalue[39] = 0;
    extvalue[32] = 7;
    extvalue[12] = 512;
    result = 0;
    while (SNDI_gettag(&info)) {
        if (info.tag < 43) {
            tagvalue[info.tag] = info.value;
            tagdata[info.tag] = (int)info.data;
            if (info.tag == 20) {
                header->userdata[header->userdatacount] = info.data;
                header->userdatasize[header->userdatacount] = info.length;
                header->userdatacount++;
            }
        } else if (info.tag >= 128 && info.tag < 174) {
            extvalue[info.tag - 128] = info.value;
            extdata[info.tag - 128] = (int)info.data;
            if (info.tag == 152) {
                header->stretch[0] = (int)info.data;
                header->stretchSize[0] = info.length;
            } else if (info.tag == 153) {
                header->stretch[1] = (int)info.data;
                header->stretchSize[1] = info.length;
            } else if (info.tag == 154) {
                header->stretch[2] = (int)info.data;
                header->stretchSize[2] = info.length;
            } else if (info.tag == 155) {
                header->stretch[3] = (int)info.data;
                header->stretchSize[3] = info.length;
            } else if (info.tag == 164) {
                header->stretch[4] = (int)info.data;
                header->stretchSize[4] = info.length;
            } else if (info.tag == 165) {
                header->stretch[5] = (int)info.data;
                header->stretchSize[5] = info.length;
            }
        } else if (info.tag == 254) {
            result = 1;
            break;
        }
    }
    header->lowVelocity = tagvalue[1];
    header->highVelocity = tagvalue[2];
    header->lowKey = tagvalue[3];
    header->highKey = tagvalue[4];
    header->priority = tagvalue[6];
    header->rootKey = tagvalue[7];
    header->unknown0e = tagvalue[8];
    header->envStages = tagvalue[9];
    header->wheelRange = tagvalue[10];
    header->pan = tagvalue[12];
    header->panRandom = tagvalue[13];
    header->volume = tagvalue[14];
    header->volumeRandom = tagvalue[15];
    header->detune = tagvalue[16];
    header->detuneRandom = tagvalue[17];
    header->volumeCurve = (signed char*)(tagdata[18] + tagvalue[18]);
    header->fxSend = tagvalue[19];
    header->wheelCurve = (signed char*)(tagdata[23] + tagvalue[23]);
    header->envelope = (int*)(tagdata[25] + tagvalue[25]);
    header->loopDataOffset[0] = tagvalue[26];
    header->loopDataOffset[1] = tagvalue[38];
    header->loopDataOffset[2] = tagvalue[39];
    header->loopDataOffset[3] = tagvalue[40];
    header->loopDataOffset[4] = tagvalue[41];
    header->loopDataOffset[5] = tagvalue[42];
    header->envelopeLevel = tagvalue[28];
    header->volLfo = (signed char*)(tagdata[29] + tagvalue[29]);
    header->volLfoLength = tagvalue[30];
    header->volLfoRandom = tagvalue[31];
    header->pitchLfo = (signed char*)(tagdata[32] + tagvalue[32]);
    header->pitchLfoLength = tagvalue[33];
    header->pitchLfoDepth = tagvalue[34];
    header->pitchLfoRandom = tagvalue[35];
    header->detuneRange = tagvalue[36];
    header->unknown1f = tagvalue[37];
    header->codecVersion = extvalue[0];
    header->channels = extvalue[2];
    header->type = extvalue[32];
    header->rate = extvalue[4];
    header->length = extvalue[5];
    header->loopStart = extvalue[6];
    header->loopEnd = extvalue[7];
    header->rendermode = extvalue[12];
    header->data = (unsigned char**)extdata[10];
    header->offsets[0] = extvalue[8];
    chan[0] = extvalue[28];
    header->offsets[1] = extvalue[9];
    chan[1] = extvalue[29];
    header->offsets[2] = extvalue[20];
    chan[2] = extvalue[30];
    header->offsets[3] = extvalue[21];
    chan[3] = extvalue[31];
    header->offsets[4] = extvalue[34];
    chan[4] = extvalue[38];
    header->offsets[5] = extvalue[35];
    chan[5] = extvalue[39];
    header->coefs[0] = (unsigned char*)extdata[15];
    header->coefs[1] = (unsigned char*)extdata[16];
    header->loopContext[0] = (unsigned short*)extdata[13];
    header->loopContext[1] = (unsigned short*)extdata[14];
    if (header->channels > 2) {
        header->coefs[2] = (unsigned char*)extdata[17];
        header->loopContext[2] = (unsigned short*)extdata[11];
    }
    if (header->channels > 3) {
        header->coefs[3] = (unsigned char*)extdata[43];
        header->loopContext[3] = (unsigned short*)extdata[40];
    }
    if (header->channels > 4) {
        header->coefs[4] = (unsigned char*)extdata[44];
        header->loopContext[4] = (unsigned short*)extdata[41];
    }
    if (header->channels > 5) {
        header->coefs[5] = (unsigned char*)extdata[45];
        header->loopContext[5] = (unsigned short*)extdata[42];
    }
    for (i = 0; i < header->channels; i++) {
        if (sndgs.channels == 2 && header->channels == 2)
            chan[i] = 0;
        header->azimuths[i] = sndgs.channelmap[header->channels - 1][i] + chan[i];
    }
    *stream = info.p;
    return result;
}
