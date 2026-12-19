// Adapted from Frontline src/ea/sst.c (CC0) with Codex. See docs/research/frontline-audio.md.
#include "SoundStreamChannel.h"

void* SNDSTRMI_getstreamptr(int);
SNDLINKNODE* SNDLINKI_pop(SNDLINKLIST*);
void SNDMEMI_free(void*);
extern "C" {
void STREAM_kill(int);
void SNDPKTPLAY_stop(int);
void SNDSYS_entercritical();
void SNDSYS_leavecritical();
}

extern "C" int SNDSTRM_purge(int index) {
    SNDSTREAMCHANNEL* stream;
    SNDLINKNODE* node;
    int i;

    SNDSYS_entercritical();
    stream = (SNDSTREAMCHANNEL*)SNDSTRMI_getstreamptr(index);
    if (!stream) {
        SNDSYS_leavecritical();
        return -8;
    }
    if (stream->voice >= 0)
        SNDPKTPLAY_stop(stream->player);
    stream->voice = -1;
    if (!stream->external)
        STREAM_kill(stream->handle);
    if (stream->newAttr.buffer[0]) {
        for (i = 0; i < stream->newFormat.channels; i++)
            SNDMEMI_free(stream->newAttr.buffer[i]);
    }
    do {
        node = SNDLINKI_pop(&stream->active);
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
