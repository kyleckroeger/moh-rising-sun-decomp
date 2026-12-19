// Adapted from Frontline src/ea/sst.c (CC0) with Codex. See docs/research/frontline-audio.md.
#include "SoundGlobals.h"
#include "SoundStreamChannel.h"

void SNDLINKI_init(SNDLINKLIST*);
int SNDSTRMI_numcreated();
int SNDSTRMI_destroyall();
void SNDSTRMI_service();
void SNDSTRMI_releasecallback(void*, void*);
void SNDSTRMI_framescallback(int, int, void*);
void iSNDserveraddclient(void (*)());

extern "C" {
int SNDPKTPLAY_overhead(int);
int SNDPKTPLAY_create(void (*)(void*, void*), void (*)(int, int, void*), void*, void*, int);
void SNDPKTPLAY_destroy(int);
void* STREAM_create(int, int, int, void*, int);
int STREAM_buffersize(int);
void SNDSTRM_setgreedylevel(int, int);
int SNDSTRM_purge(int);
}

int SNDSTRMI_create(SNDPLAYOPTS* opts, int requests, int packetCount, void* memory, int size, int handle,
                    int external) {
    SNDLINKNODE* nodes;
    int i;
    SNDSTREAMCHANNEL* stream;
    unsigned char* packets;
    int index;
    int overhead;
    void* created;

    for (i = 0; i < sndgs.packetplayercount; i++) {
        if (!sndss[i]) {
            index = i;
            goto found;
        }
    }
    return -9;
found:
    stream = (SNDSTREAMCHANNEL*)memory;
    size -= sizeof(SNDSTREAMCHANNEL);
    memory = (unsigned char*)memory + sizeof(SNDSTREAMCHANNEL);
    memset(stream, 0, sizeof(SNDSTREAMCHANNEL));
    nodes = (SNDLINKNODE*)memory;
    memory = nodes + requests;
    size -= requests * sizeof(SNDLINKNODE);
    overhead = SNDPKTPLAY_overhead(packetCount);
    packets = (unsigned char*)memory;
    memory = packets + overhead;
    size -= overhead;
    SNDLINKI_init(&stream->active);
    SNDLINKI_init(&stream->finished);
    for (i = 0; i < requests; i++)
        SNDLINKI_push(&stream->finished, &nodes[i]);
    stream->player = SNDPKTPLAY_create(SNDSTRMI_releasecallback, SNDSTRMI_framescallback, stream, packets,
                                       SNDPKTPLAY_overhead(packetCount));
    if (stream->player < 0)
        return stream->player;
    if (external) {
        stream->handle = handle;
        stream->external = 1;
    } else {
        created = STREAM_create(requests + 2, 1, 1, memory, size);
        if (!created) {
            SNDPKTPLAY_destroy(stream->player);
            return -9;
        }
        stream->handle = (int)created;
        stream->external = 0;
    }
    stream->serial = 0;
    stream->voice = -1;
    stream->opts = *opts;
    if (!SNDSTRMI_numcreated()) {
        iSNDserveraddclient(SNDSTRMI_service);
        sndgs.destroystreams = (void (*)(void))SNDSTRMI_destroyall;
    }
    sndss[index] = stream;
    if (!external)
        SNDSTRM_setgreedylevel(index, STREAM_buffersize(stream->handle) / 3);
    stream->newAttr.buffer[0] = 0;
    SNDSTRM_purge(index);
    return index;
}
