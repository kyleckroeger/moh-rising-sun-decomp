// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundGlobals.h"
#include "SoundPacket.h"

extern "C" void SNDSYS_entercritical();
extern "C" void SNDSYS_leavecritical();
int SNDPLATFORM_packetoverhead(void);
int SNDPLATFORM_packetplaycreate(int, void*);

int SNDPKTPLAYI_gethighchannel(int voice, int count) {
    int highest = -1;
    int result = -1;
    for (int i = 0; i < count; ++i) {
        int channel = sndgs.voices[voice].channels[i];
        if (channel > highest) {
            highest = channel;
            result = i;
        }
    }
    return result;
}

int SNDPKTPLAYI_overhead(int packets) {
    return packets * 32 + 156;
}

extern "C" int SNDPKTPLAY_overhead(int packets) {
    int size = SNDPKTPLAYI_overhead(packets);

    return size + SNDPLATFORM_packetoverhead();
}

extern "C" int SNDPKTPLAY_create(void (*release)(void*, void*),
                                 void (*framesdone)(int, int, void*), void* data,
                                 void* memory, unsigned int size) {
    int i;
    SNDSYS_entercritical();
    i = 0;
    if (i < sndgs.packetplayercount) {
        SNDPKTPLAYER** table = sndpps.players;
        for (; i < sndgs.packetplayercount; ++i) {
            SNDPKTPLAYER** slot = (SNDPKTPLAYER**)((char*)table + (i << 2));
            if (!*slot)
                goto found;
        }
    }
    SNDSYS_leavecritical();
    return -9;

found:
    if (SNDPLATFORM_packetplaycreate(i, memory) < 0) {
        SNDSYS_leavecritical();
        return -6;
    }
    void* base = memory;
    memory = (char*)memory + SNDPLATFORM_packetoverhead();
    size -= SNDPLATFORM_packetoverhead();
    SNDPKTPLAYER* player = (SNDPKTPLAYER*)memory;
    player->maxpackets = (size - 156) / 32;
    player->memory = base;
    player->release = release;
    player->framesdone = framesdone;
    player->data = data;
    player->handle = -1;
    sndpps.players[i] = player;
    SNDSYS_leavecritical();
    return i;
}
