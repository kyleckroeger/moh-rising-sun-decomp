// AI-assisted GR8E69 reconstruction. See docs/research/ea-audio-service.md.
#include "SoundPacket.h"
#include "SoundPlayOptions.h"

// GR8E69 stream views from sst_stream.cpp. Only the fields accessed here
// are named, and the member names and callback signatures are inferred.
struct SNDSAMPLEATTR {
    short unknown00;
    unsigned char unknown02;
    unsigned char unknown03;
    unsigned char unknown04;
    unsigned char unknown05;
    unsigned char unknown06;
    unsigned char unknown07;
    unsigned short unknown08;
    unsigned short unknown0a;
    int unknown0c[3];
    void* buffer[6];
    int size[6];
    unsigned int event[4];
    int eventData[4];
};

struct SNDFILTERDEF {
    char unknown[16];
    void* process;
    void* release;
};

struct SNDSTREAMCHANNEL {
    int handle;
    volatile int voice;
    volatile int player;
    volatile int serial;
    signed char state;
    volatile unsigned char external;
    unsigned char unknown012[2];
    SNDSAMPLEFORMAT format;
    SNDSAMPLEFORMAT newFormat;
    SNDSAMPLEATTR attr;
    SNDSAMPLEATTR newAttr;
    SNDPLAYOPTS opts;
    SNDFILTERDEF filters[1];
};

extern "C" int SNDPKTPLAY_start(int, SNDSAMPLEFORMAT*, SNDSAMPLEATTR*, SNDPLAYOPTS*);
extern "C" int SNDCTRL_filteradd(int, SNDFILTERDEF*);

void SNDSTRMI_startstream(SNDSTREAMCHANNEL* stream) {
    stream->voice = SNDPKTPLAY_start(stream->player, &stream->format, &stream->attr, &stream->opts);
    for (unsigned int i = 0; i < 1; ++i) {
        if (stream->filters[i].process)
            SNDCTRL_filteradd(stream->voice, &stream->filters[i]);
    }
    stream->state = 1;
}
