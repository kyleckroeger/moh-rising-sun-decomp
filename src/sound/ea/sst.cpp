// EA's sound streams (sst.c). A stream reads chunks from a file stream and submits them to a packet player: header chunks
// ("SCHl") give the format of the request that starts, data chunks ("SCDl") a packet each. The functions, sndss and the
// structs in the signatures are named by the symbols; the members and the static helpers are inferred.
// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SNDStream.h"
#include "SNDTypes.h"
#include "SNDPacketPlayer.h"
#include "SNDGlobals.h"

struct TAGGEDPATCH;
struct STREAMCHUNKHDR;
enum { CHUNK_HEADER = 0x5343486C, CHUNK_DATA = 0x5343446C, CHUNK_END = 0x6C454353 };   // "SCHl", "SCDl", "lECS"
extern "C" {
int memcmp(const void*, const void*, unsigned int);
void* memset(void*, int, unsigned long);
int SNDCTRL_filteradd(int, SNDFILTERDEF*);
int SNDPKTPLAY_create(void (*)(void*, void*), void (*)(int, int, void*), void*, void*, int);
void SNDPKTPLAY_destroy(int);
int SNDPKTPLAY_framesoutstanding(int);
int SNDPKTPLAY_overhead(int);
int SNDPKTPLAY_start(int, SNDSAMPLEFORMAT*, SNDSAMPLEATTR*, SNDPLAYOPTS*);
void SNDPKTPLAY_stop(int);
void SNDPKTPLAY_submit(int, SNDPKTSUBMIT*);
int SNDPKTPLAY_submitspace(int);
int SNDSTRM_destroy(int);
int SNDSTRM_purge(int);
void SNDSTRM_setgreedylevel(int, int);
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
int STREAM_buffersize(int);
void* STREAM_create(int, int, int, void*, int);
void STREAM_destroy(int);
unsigned char* STREAM_get(int);
void* STREAM_gettable(int);
void STREAM_kill(int);
int STREAM_queuefile(int, const char*, int, int);
int STREAM_queuemem(int, void*, int, int);
void STREAM_release(int, unsigned char*);
int STREAM_state(int);
}
void SNDI_patchtohdr(void*, TAGGEDPATCH*, SNDSAMPLEFORMAT*, SNDSAMPLEATTR*, SNDSAMPLEDESC*, unsigned char*);
void SNDMEMI_free(void*);
void iSNDserveraddclient(void (*)(void));
void iSNDserverremoveclient(void (*)(void));
int SNDSTRMI_numcreated(void);
void SNDSTRMI_parsedata(SNDSTREAMCHANNEL* stream, STREAMCHUNKHDR* chunk);

extern "C" SNDSTREAMCHANNEL* sndss[32];
SNDSTREAMCHANNEL* sndss[32];

void SNDSTRMI_startstream(SNDSTREAMCHANNEL* stream) {
    stream->voice = SNDPKTPLAY_start(stream->player, &stream->format, &stream->attr, &stream->opts);
    for (unsigned int i = 0; i < 1; ++i) {
        if (stream->filter[i].process)
            SNDCTRL_filteradd(stream->voice, &stream->filter[i]);
    }
    stream->state = 1;
}

/* A format's data rate in bytes per second: the codec's size in bits per 256 samples, except for 16-bit PCM. */
int SNDSTRMI_calcdatarate(SNDSAMPLEFORMAT* format) {
    int channels;
    int rate;
    int bits;

    rate = format->rate;
    bits = 0;
    channels = format->channels;
    rate *= channels;
    if (format->type == 10)
        bits = 136;
    else if (format->type == 4)
        bits = 51;
    else if (format->type == 22)
        bits = 102;
    else if (format->type == 7)
        bits = 512;
    else if (format->type == 16)
        return channels * 8;
    else if (format->type == 23)
        return channels * 8;
    return rate * bits >> 8;
}

int SNDSTRMI_destroyall(void) {
    for (int i = 0; i < sndgs.opts.packetPlayers; i++)
        SNDSTRM_destroy(i);
    return 0;
}

SNDSTREAMCHANNEL* SNDSTRMI_getstreamptr(int handle) {
    if (handle >= sndgs.opts.packetPlayers || handle < 0)
        return 0;
    return sndss[handle];
}

int SNDSTRMI_removerequest(int handle) {
    SNDSTREAMCHANNEL* stream = sndss[handle & 0xFF];
    SNDSTREAMREQUEST* node = SNDSTRMI_getrequestptr(handle);

    SNDLINKI_remove(&stream->active, node);
    SNDLINKI_push(&stream->finished, node);
    if (stream->current == node)
        stream->current = 0;
}

void SNDSTRMI_releasecallback(void* data, void*) {
    unsigned char* chunk = *(unsigned char**)((char*)data - 4);

    STREAM_release(sndss[(unsigned char)*(int*)chunk]->handle, chunk);
}

void SNDSTRMI_framescallback(int, int frames, void* data) {
    SNDSTREAMCHANNEL* stream = (SNDSTREAMCHANNEL*)data;
    int extra = 0;
    int count = 0;

    for (;;) {
        SNDSTREAMREQUEST* request;

        count++;
        request = (SNDSTREAMREQUEST*)stream->active.head;
        if (count > 200) {
            SNDSTRMI_removerequest(request->handle);
            return;
        }
        if (frames > request->left) {
            extra = frames - request->left;
            frames -= extra;
        }
        request->done += frames;
        request->left -= frames;
        if (request->done >= request->total)
            SNDSTRMI_removerequest(request->handle);
        if (!extra)
            return;
        frames = extra;
        extra = 0;
    }
}

int SNDSTRMI_parseheader(int index, STREAMCHUNKHDR* chunk) {
    SNDSTREAMCHANNEL* stream = sndss[index];
    SNDSTREAMREQUEST* request;
    SNDSAMPLEDESC desc;
    SNDUSERDATAINFO event;
    int i = 0;
    int j;

    if (!stream->current)
        stream->current = (SNDSTREAMREQUEST*)stream->active.head;
    else
        stream->current = (SNDSTREAMREQUEST*)stream->current->next;
    request = stream->current;
    SNDI_patchtohdr(0, (TAGGEDPATCH*)((char*)chunk + 8), &stream->newFormat, &stream->newAttr, &desc, &request->generic);
    request->total = desc.frames;
    request->started = 0;
    while (stream->newAttr.userdata[i]) {
        event.event = 3;
        event.data = stream->newAttr.userdata[i];
        event.size = stream->newAttr.userdatasize[i];
        event.handle = request->handle;
        stream->newAttr.userdata[i] = 0;
        stream->newAttr.userdatasize[i] = 0;
        i++;
        for (j = 0; j < sndgs.userdataclients; j++)
            sndgs.userdataclient[j](&event);
    }
    STREAM_release(stream->handle, (unsigned char*)chunk);
    request->rate = SNDSTRMI_calcdatarate(&stream->newFormat);
    if (memcmp(&stream->format, &stream->newFormat, sizeof(SNDSAMPLEFORMAT)) != 0
        || memcmp(&stream->attr, &stream->newAttr, sizeof(SNDSAMPLEATTR)) != 0 || stream->newAttr.stretch[0]) {
        if (stream->format.rate) {
            stream->state = 2;
            return 0;
        }
        stream->format = stream->newFormat;
        stream->attr = stream->newAttr;
        stream->newAttr.stretch[0] = 0;
    }
    if (stream->state != 1) {
        SNDSTRMI_startstream(stream);
        stream->state = 1;
    }
    return 0;
}

int SNDSTRMI_isheld(SNDSTREAMCHANNEL* stream);

/* hands a chunk to the data or header parser (or releases an
   unknown one); false when a header was parsed */
int SNDSTRMI_parsechunk(int index, STREAMCHUNKHDR* chunk);
void SNDSTRMI_service(void);

static inline unsigned int ReadPacketWord(const unsigned int* value) {
    return *value;
}

void SNDSTRMI_parsedata(SNDSTREAMCHANNEL* stream, STREAMCHUNKHDR* chunk) {
    SNDPKTSUBMIT packet;
    SNDSTREAMREQUEST* request = stream->current;
    int value;
    int i;
    int* offsets;
    unsigned char* base;

    // Both paths read the same native-endian word in the GameCube build.
    if (request->generic) {
        value = ReadPacketWord((unsigned int*)chunk + 2);
        packet.frames = value;
    } else {
        packet.frames = ((int*)chunk)[2];
    }
    offsets = (int*)((char*)chunk + 12);
    base = (unsigned char*)offsets + stream->format.channels * 4;
    for (i = 0; i < stream->format.channels; i++) {
        if (request->generic) {
            value = ReadPacketWord((unsigned int*)offsets + i);
            packet.data[i] = base + value;
        } else {
            packet.data[i] = base + offsets[i];
        }
    }
    if (!packet.frames) {
        STREAM_release(stream->handle, (unsigned char*)chunk);
        return;
    }
    offsets = (int*)packet.data[0];
    ((STREAMCHUNKHDR**)offsets)[-1] = chunk;
    *(int*)chunk = request->handle;
    request->left += packet.frames;
    packet.first = request->started;
    SNDPKTPLAY_submit(stream->player, &packet);
    request->started = 1;
}

int SNDSTRMI_parsechunk(int index, STREAMCHUNKHDR* chunk) {
    SNDSTREAMCHANNEL* stream = sndss[index];

    if (*(int*)chunk == CHUNK_DATA) {
        SNDSTRMI_parsedata(stream, chunk);
    } else if (*(int*)chunk == CHUNK_HEADER) {
        SNDSTRMI_parseheader(index, chunk);
        return 0;
    } else {
        STREAM_release(stream->handle, (unsigned char*)chunk);
    }
    return 1;
}

int SNDSTRMI_isheld(SNDSTREAMCHANNEL* stream) {
    SNDSTREAMREQUEST* request = stream->current;
    unsigned int buffered;

    if (!request)
        return 0;
    if (!request->rate)
        return 0;
    if (request->hold < 0)
        return 1;
    if (request->hold) {
        buffered = (unsigned int)STREAM_gettable(stream->handle);
        if (buffered > 4000000)
            buffered = 4000000;
        if (buffered * 1000 / request->rate >= request->hold) {
            request->hold = 0;
            return 0;
        }
        if (STREAM_state(stream->handle) == 2) {
            request->hold = 0;
            return 0;
        }
        if (stream->finished.count <= 0 && STREAM_state(stream->handle) == 0) {
            request->hold = 0;
            return 0;
        }
        return 1;
    }
    return 0;
}

void SNDSTRMI_service(void) {
    SNDSTREAMCHANNEL* stream;
    int i;
    int more;
    int count;
    STREAMCHUNKHDR* chunk;

    SNDSYS_entercritical();
    for (i = 0; i < sndgs.opts.packetPlayers; i++) {
        stream = sndss[i];
        if (!stream || !stream->active.count)
            continue;
        if (stream->state == 2) {
            if (SNDPKTPLAY_framesoutstanding(stream->player) > 0)
                continue;
            stream->format = stream->newFormat;
            stream->attr = stream->newAttr;
            stream->newAttr.stretch[0] = 0;
            SNDPKTPLAY_stop(stream->player);
            SNDSTRMI_startstream(stream);
        }
        if (SNDSTRMI_isheld(stream))
            continue;
        if (stream->state == 1) {
            count = SNDPKTPLAY_submitspace(stream->player);
            if (count <= 0)
                continue;
        } else {
            count = 8;
        }
        more = 0;
        do {
            count--;
            chunk = (STREAMCHUNKHDR*)STREAM_get(stream->handle);
            if (chunk)
                more = SNDSTRMI_parsechunk(i, chunk);
        } while (more && count > 0);
    }
    SNDSYS_leavecritical();
}

int SNDSTRMI_numcreated(void) {
    int i;
    int count = 0;

    for (i = 0; i < sndgs.opts.packetPlayers; i++) {
        if (sndss[i])
            count++;
    }
    return count;
}

int SNDSTRMI_create(SNDPLAYOPTS* opts, int requests, int packetCount, void* memory, int size, int handle,
                    int external) {
    SNDSTREAMREQUEST* nodes;
    int i;
    SNDSTREAMCHANNEL* stream;
    unsigned char* packets;
    int index;
    int overhead;
    void* created;

    for (i = 0; i < sndgs.opts.packetPlayers; i++) {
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
    nodes = (SNDSTREAMREQUEST*)memory;
    memory = nodes + requests;
    size -= requests * sizeof(SNDSTREAMREQUEST);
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
    stream->newAttr.stretch[0] = 0;
    SNDSTRM_purge(index);
    return index;
}

int SNDSTRMI_queue(int index, int user, char* data, int size, int type) {
    SNDSTREAMCHANNEL* stream = SNDSTRMI_getstreamptr(index);
    SNDSTREAMREQUEST* node;
    int handle;
    int result;

    if (!stream)
        return -8;
    if (!stream->finished.count)
        return -13;
    if (type == 0)
        handle = STREAM_queuefile(stream->handle, data, size, CHUNK_END);
    else if (type == 1)
        handle = STREAM_queuemem(stream->handle, data, 0, CHUNK_END);
    else
        handle = size;
    if (!handle)
        return -1;
    SNDSYS_entercritical();
    node = (SNDSTREAMREQUEST*)SNDLINKI_pop(&stream->finished);
    memset(node, 0, sizeof(SNDSTREAMREQUEST));
    SNDLINKI_pushtail(&stream->active, node);
    node->request = handle;
    stream->serial += 256;
    if (stream->serial < 0)
        stream->serial = 0;
    node->handle = stream->serial | index;
    node->hold = user;
    result = node->handle;
    SNDSYS_leavecritical();
    return result;
}

extern "C" int SNDSTRM_create(SNDPLAYOPTS* opts, int requests, int players, void* memory, int size) {
    return SNDSTRMI_create(opts, requests, players, memory, size, 0, 0);
}

extern "C" int SNDSTRM_destroy(int index) {
    SNDSTREAMCHANNEL* stream = SNDSTRMI_getstreamptr(index);

    if (!stream)
        return -8;
    SNDSTRM_purge(index);
    if (SNDSTRMI_numcreated() == 1) {
        iSNDserverremoveclient(SNDSTRMI_service);
        sndgs.destroystreams = 0;
    }
    SNDPKTPLAY_destroy(stream->player);
    {
        int handle = stream->handle;
        int external = stream->external;

        sndss[index] = 0;
        if (!external)
            STREAM_destroy(handle);
    }
    return 0;
}

extern "C" int SNDSTRM_queuefile(int index, int user, char* name, int size) {
    return SNDSTRMI_queue(index, user, name, size, 0);
}

extern "C" int SNDSTRM_purge(int index) {
    SNDSTREAMCHANNEL* stream;
    SNDSTREAMREQUEST* node;
    int i;

    SNDSYS_entercritical();
    stream = SNDSTRMI_getstreamptr(index);
    if (!stream) {
        SNDSYS_leavecritical();
        return -8;
    }
    if (stream->voice >= 0)
        SNDPKTPLAY_stop(stream->player);
    stream->voice = -1;
    if (!stream->external)
        STREAM_kill(stream->handle);
    if (stream->newAttr.stretch[0]) {
        for (i = 0; i < stream->newFormat.channels; i++)
            SNDMEMI_free(stream->newAttr.stretch[i]);
    }
    do {
        node = (SNDSTREAMREQUEST*)SNDLINKI_pop(&stream->active);
        if (node)
            SNDLINKI_push(&stream->finished, node);
    } while (node);
    stream->current = 0;
    stream->state = 0;
    memset(&stream->format, 0, sizeof(SNDSAMPLEFORMAT));
    memset(&stream->newFormat, 0, sizeof(SNDSAMPLEFORMAT));
    memset(&stream->attr, 0, sizeof(SNDSAMPLEATTR));
    memset(&stream->newAttr, 0, sizeof(SNDSAMPLEATTR));
    SNDSYS_leavecritical();
    return 0;
}
