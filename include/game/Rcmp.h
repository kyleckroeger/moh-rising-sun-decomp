#ifndef RCMP_H
#define RCMP_H

// RCMP, the movie player. Class and method names come from the original symbols; member names
// follow what the code does with them. Codec slot names other than the destructor are inferred. The original table has
// pure virtuals in those slots; they are declared plainly here so that a unit does not own the table.
namespace RCMP {

class DECODER;
class STREAMER;
class FRAME;

// The memory hooks; a virtual table pointer follows them at +12.
class RCMP_SYSTEM {
public:
    RCMP_SYSTEM();
    virtual ~RCMP_SYSTEM() {}
    void SetREALDefaults();
    // Inferred. Each class's operator new calls it with an empty name; the files that allocate define those operators
    // themselves, as the string is only in their pools.
    void *Allocate(const char *name, unsigned int size) { return allocate(name, size, 0, 0, (int)field8); }

    void *(*allocate)(const char *, int, int, int, int);
    int (*release)(void *);
    void *field8;
};

extern RCMP_SYSTEM rcmp_sys;

class CHUNK {
public:
    CHUNK();
    static void *operator new(unsigned int);
    static void operator delete(void *p) { rcmp_sys.release(p); }
    ~CHUNK() {}

    void *data;
    void *next;
    unsigned int size;
};

typedef void (*GETCHUNKFUNC)(DECODER *, STREAMER *, CHUNK **);
typedef void (*RELEASECHUNKFUNC)(DECODER *, STREAMER *, CHUNK *);

class CODEC_IDATA {
public:
    CODEC_IDATA();
    CODEC_IDATA(STREAMER *, GETCHUNKFUNC, RELEASECHUNKFUNC, unsigned int);

    STREAMER *streamer;
    GETCHUNKFUNC getChunk;
    RELEASECHUNKFUNC releaseChunk;
    unsigned int value;
};

class CODEC {
public:
    static void operator delete(void *p) { rcmp_sys.release(p); }
    virtual ~CODEC() {}
    static void *operator new(unsigned int);
    virtual int Init(DECODER *, CHUNK *);
    virtual FRAME *GetFrame(unsigned int);
    virtual unsigned int GetCurrentFrameNumber();
    virtual float GetFrameRate();
    virtual void ReleaseFrame(FRAME *);
};

class DECODER {
public:
    DECODER(const CODEC_IDATA *);
    static void *operator new(unsigned int);
    virtual ~DECODER();
    static void operator delete(void *p) { rcmp_sys.release(p); }
    int ChooseCodec(CODEC *, CHUNK *);
    void FreeChosenCodec();
    unsigned int GetCurrentFrameNumber();
    float GetFrameRate();
    FRAME *GetFrame(unsigned int);
    void ReleaseFrame(FRAME *);
    CHUNK *GetChunk();
    void ReleaseChunk(CHUNK *);

    CHUNK *pending;
    CODEC_IDATA idata;
    CODEC *codec;
};

class AUDIO_PLAYER {
public:
    AUDIO_PLAYER(int, int);
    static void *operator new(unsigned int);
    ~AUDIO_PLAYER();
    static void operator delete(void *p) { rcmp_sys.release(p); }
    int SetSpeed(unsigned int);
    int StartSound();
    int SetVol(unsigned int);

    float speed;
    void *buffer;
    int field08;
    int stream;
    int request;
};

}

#endif
