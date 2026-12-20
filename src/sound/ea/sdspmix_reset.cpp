// AI-assisted GR8E69 reconstruction. See docs/research/ea-audio-service.md.
struct _AXVPB;
struct SNDDRVMIXCHANNEL {
    _AXVPB* voice;
    unsigned long mode;
    int volume;
    int field0C;
    int field10;
    char field14[16];
    unsigned short v;
    unsigned short v1;
    unsigned short vL;
    unsigned short vL1;
    unsigned short vR;
    unsigned short vR1;
    unsigned short vS;
    unsigned short vS1;
    unsigned short vAL;
    unsigned short vAL1;
    unsigned short vAR;
    unsigned short vAR1;
    unsigned short vAS;
    unsigned short vAS1;
    unsigned short vBL;
    unsigned short vBL1;
    unsigned short vBR;
    unsigned short vBR1;
    unsigned short vBS;
    unsigned short vBS1;
};

void SNDDRV_DSPMixerResetChannel(SNDDRVMIXCHANNEL* channel) {
    channel->mode = 0x50000000;
    channel->volume = 0;
    channel->vL = channel->vR = channel->vS =
        channel->vAL = channel->vAR = channel->vAS =
        channel->vBL = channel->vBR = channel->vBS = 0;
    channel->v = 0;
}
