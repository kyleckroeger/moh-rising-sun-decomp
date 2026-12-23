#ifndef GAME_SOUND_PACKET_H
#define GAME_SOUND_PACKET_H

// Inferred packet-player views shared by stream startup and playback.
struct SNDSAMPLEFORMAT {
    unsigned short rate;
    unsigned char channels;
    unsigned char type;
};

// Only two fields of the 256-byte patch header participate in mode selection.
struct SNDIPATCHHEADER {
    char pad0[3];
    unsigned char channels;
    char pad4[20];
    unsigned short modes;
    char pad1a[230];
};

/* inferred: a packet as queued in a player */
struct SNDPKTPLAYPACKET {
    int sequence;
    int frames : 31;
    int first : 1;
    void* data[6];
};

/* inferred: a packet as submitted (the stream layer's packet) */
struct SNDPKTSUBMIT {
    int unknown00;
    unsigned int frames : 31;
    unsigned int first : 1;
    int unknown08;
    void* data[6];
};

struct SNDPKTPLAYER {
    int handle;
    volatile int sequence;
    volatile unsigned int releasedcount;
    volatile unsigned int consumedcount;
    volatile unsigned int readcount[6];
    volatile short read[6];
    volatile short queued[6];
    volatile short maxpackets;
    volatile signed char primary;
    signed char active;
    volatile short released;
    volatile short write;
    volatile unsigned int frames;
    volatile unsigned int pending;
    void* memory;
    void (*release)(void*, void*);
    void (*framesdone)(int, int, void*);
    void* data;
    SNDSAMPLEFORMAT format;
    void* buffers[6];
    SNDPKTPLAYPACKET packets[1];
};

/* inferred: a deferred callback (type 0: frames done, 1: packet released) */
struct SNDPKTCALLBACK {
    unsigned short type;
    unsigned short player;
    int data;
};

struct SNDPPSVIEW {
    int count;
    SNDPKTCALLBACK callbacks[96];
    SNDPKTPLAYER* players[8]; // Prefix used by the GameCube output settings.
};

extern "C" SNDPPSVIEW sndpps;

#endif
