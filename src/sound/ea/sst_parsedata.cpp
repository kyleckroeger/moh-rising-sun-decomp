// Adapted from Frontline src/ea/sst.c (CC0) with Codex. See docs/research/frontline-audio.md.
#include "SoundStreamChannel.h"

#if defined(DECOMP_COMPARE)
struct STREAMCHUNKHDR;
extern "C" void STREAM_release(int, unsigned char*);
extern "C" void SNDPKTPLAY_submit(int, SNDPKTSUBMIT*);

static inline unsigned int ReadPacketWord(const unsigned int* value) {
    return *value;
}

void SNDSTRMI_parsedata(SNDSTREAMCHANNEL* stream, STREAMCHUNKHDR* chunk) {
    SNDPKTSUBMIT packet;
    SNDLINKNODE* request = stream->current;
    int i;
    int* offsets;
    unsigned char* base;

    // Both paths read the same native-endian word in the GameCube build.
    if (request->patchdata[0])
        packet.frames = ReadPacketWord((unsigned int*)chunk + 2);
    else
        packet.frames = ((int*)chunk)[2];
    offsets = (int*)((char*)chunk + 12);
    base = (unsigned char*)offsets + stream->format.channels * 4;
    for (i = 0; i < stream->format.channels; i++) {
        if (request->patchdata[0])
            packet.data[i] = base + ReadPacketWord((unsigned int*)offsets + i);
        else
            packet.data[i] = base + offsets[i];
    }
    if (!packet.frames) {
        STREAM_release(stream->handle, (unsigned char*)chunk);
        return;
    }
    ((STREAMCHUNKHDR**)packet.data[0])[-1] = chunk;
    *(int*)chunk = request->handle;
    request->left += packet.frames;
    packet.first = request->started;
    SNDPKTPLAY_submit(stream->player, &packet);
    request->started = 1;
}
#endif
