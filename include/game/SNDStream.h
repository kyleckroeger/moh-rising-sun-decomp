#ifndef GAME_SNDSTREAM_H
#define GAME_SNDSTREAM_H

#include "SNDFilter.h"
#include "SNDFilter.h"
#include "SNDFilter.h"
#include "SNDFilter.h"
#include "SNDTypes.h"

/* Sound streams (sst.c and the sst*.c files). SNDSTREAMCHANNEL and SNDLINKNODE are named by the mangled symbols; the request's name
   and all the members are inferred. Adapted from the Frontline decompilation's include/game/SNDStream.h (CC0); see docs/research/frontline-audio.md. */

/* a queued file, memory block or external stream handle (the original rereads the volatile members) */
struct SNDSTREAMREQUEST : SNDLINKNODE {
    int request;                     /* 0x08: the file stream's handle for it */
    volatile int handle;             /* 0x0c: a serial number, and the stream's index in the low byte */
    unsigned int rate;               /* 0x10: bytes per second; 0 until the header is read */
    volatile unsigned int done;      /* 0x14: frames played */
    volatile unsigned int total;     /* 0x18: frames */
    volatile unsigned int left;      /* 0x1c: frames submitted and not played yet */
    volatile int hold;               /* 0x20: milliseconds to buffer before starting; negative holds it */
    unsigned char started;           /* 0x24: a packet was submitted */
    unsigned char generic;           /* 0x25: its patch is a generic one ("GSTR"), as SNDI_patchtohdr says */
};

struct SNDSTREAMCHANNEL {
    int handle;                      /* 0x00: the file stream */
    volatile int voice;              /* 0x04: the handle of the sound playing it, or -1 */
    volatile int player;             /* 0x08: the packet player */
    volatile int serial;             /* 0x0c: the last request's, in steps of 256 */
    signed char state;               /* 0x10: 0 stopped, 1 playing, 2 waiting for the old format's packets to end */
    volatile signed char external;            /* 0x11: the file stream belongs to the caller */
    unsigned char unknown12[2];
    SNDSAMPLEFORMAT format;          /* 0x14: of the packets being submitted */
    SNDSAMPLEFORMAT newFormat;       /* 0x18: of the last header read */
    SNDSAMPLEATTR attr;              /* 0x1c */
    SNDSAMPLEATTR newAttr;           /* 0x84 */
    SNDPLAYOPTS opts;                /* 0xec: kept for the next sound that plays the stream */
    SNDFILTERDEF filter[1];          /* 0x104: a filter to add to each sound */
    SNDLINKLIST active;              /* 0x11c: requests, the current one first */
    SNDLINKLIST finished;            /* 0x128: free ones */
    SNDSTREAMREQUEST* current;       /* 0x134: the one being read */
};

extern "C" SNDSTREAMCHANNEL* sndss[];

SNDSTREAMCHANNEL* SNDSTRMI_getstreamptr(int stream);
SNDSTREAMREQUEST* SNDSTRMI_getrequestptr(int request);

/* what SNDSTRM_status and SNDSTRM_requeststatus report (the struct names are inferred too); times in milliseconds */
struct SNDSTREAMSTATUS {
    int requests;                    /* queued */
    int request;                     /* the current one's handle */
    int buffered;
};

struct SNDSTREAMREQUESTSTATUS {
    unsigned int state;              /* 0 not started, 1 its packets follow another request's, 2 playing, 3 unknown or done */
    unsigned int played;
    unsigned int remaining;
    unsigned int buffered;           /* submitted to the packet player */
};

extern "C" {
int SNDSTRM_create(SNDPLAYOPTS* opts, int requests, int players, void* memory, int size);
int SNDSTRM_createtap(int arg0, SNDPLAYOPTS* opts, int arg2, int arg3, void* buffer, int size);
int SNDSTRM_destroy(int stream);
int SNDSTRM_purge(int stream);
int SNDSTRM_overhead(int channels, int buffers);
int SNDSTRM_overheadtap(int channels, int buffers);
int SNDSTRM_queuefile(int stream, int user, char* name, int position);
int SNDSTRM_queuerequestid(int stream, int flags, int request);
int SNDSTRM_modifyhold(int request, int hold);
int SNDSTRM_setgreedylevel(int stream, int level);
int SNDSTRM_vol(int stream, int volume);
int SNDSTRM_autovol(int stream, int time, int volume);
int SNDSTRM_getprogvol(int stream);
int SNDSTRM_pitchmult(int stream, int multiplier);
int SNDSTRM_status(int stream, SNDSTREAMSTATUS* status);
int SNDSTRM_requeststatus(int request, SNDSTREAMREQUESTSTATUS* status);
}

#endif
