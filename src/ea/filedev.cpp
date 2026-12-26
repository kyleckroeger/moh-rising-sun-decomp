// EA's file device (filedev.cpp): files on the disc, read by a thread of its own, and on the debugging host ("hd:").
// AI-assisted reconstruction; the read path is adapted from the Frontline decompilation (CC0). See
// docs/research/frontline-runtime.md. The function and object names are the original symbols; members are inferred.
#include "EACore.h"
#include "EAFileDevice.h"
#include <ctype.h>
#include <dolphin/os/OSCache.h>
#include <dolphin/os/OSMessage.h>
#include <dolphin/os/OSThread.h>

extern "C" {
void REAL_abortmessage(const char*, ...);
void PCinit();
int PCopen(const char*, int, int);
int PCcreat(const char*, int);
int PCclose(int);
int PClseek(int, int, int);
int PCread(int, void*, int);
int PCwrite(int, void*, int);
}

/* the read in progress */
struct READREQUEST {
    int state;                       /* 1 a short read through temp, 2 a misaligned head, 3 a run read in place, 4 a chunk of at
                                        most 16 KB through temp, 5 finished */
    int dest;
    int offset;
    int size;
    int destAlignedDown;
    int destAlignedUp;
    int destEnd;
    int destEndAligned;
    int offsetAligned;
    int offsetAlignedUp;
    int offsetEnd;
    int offsetEndAligned;
    int misalign;
    int headLength;
    int queued;
    HANDLE_def* handle;              /* what readfile was asked for */
    void* buffer;
    volatile int requestOffset;
    volatile int requestSize;
    unsigned char unknown4c[20];
    char temp[32768] __attribute__((aligned(32)));
};

READREQUEST gCurRead;
static OSThread ReadFileThread;
static char ReadFileThreadStackMem[0x2000];
int ReadFileThreadStackSize = 0x2000;
char* ReadFileThreadStack = ReadFileThreadStackMem;
OSMessageQueue ReadFileThreadMsgQ;
void* ReadFileThreadMsgData[32];

static void AyncDVDCallback(long, DVDFileInfo*);
static void* ReadFileThreadFunc(void*);

void initfiledev() {
    OSCreateThread(&ReadFileThread, ReadFileThreadFunc, 0, ReadFileThreadStack + ReadFileThreadStackSize,
                   ReadFileThreadStackSize, 2, 1);
    OSInitMessageQueue(&ReadFileThreadMsgQ, ReadFileThreadMsgData, 32);
    OSResumeThread(&ReadFileThread);
    PCinit();
}

void killfiledev() {
    OSCancelThread(&ReadFileThread);
}

static int openfile_plat(const char* name, unsigned int mode, int* file) {
    switch (mode & 7) {
    case 0:
        *file = PCopen(name, 2, 0);
        break;
    case 1:
        *file = PCopen(name, 0, 0);
        break;
    case 2:
        *file = PCopen(name, 2, 0);
        if (*file == -1)
            *file = PCcreat(name, 0);
        break;
    case 6:
        *file = PCcreat(name, 0);
        break;
    default:
        REAL_abortmessage("openfile - ILLEGAL OPEN MODE (%d).\n", mode);
        *file = -1;
        return 0;
    }
    return *file != -1;
}

static void FixSlash(char* dst, const char* src) {
    int i;

    for (i = 0; src[i]; i++) {
        if (src[i] == '\\')
            dst[i] = '/';
        else
            dst[i] = src[i];
    }
    dst[i] = src[i];
}

// Returns the prefix's length when name starts with it, ignoring case, else 0.
static int MyStrCmpi(const char* name, const char* prefix) {
    int i;
    char c;

    for (i = 0;; i++) {
        c = prefix[i];
        if (c == 0)
            return i;
        if (tolower(name[i]) != c)
            break;
    }
    return 0;
}

// Opens a file of the debugging host when the mode's bit 0 is clear or the name starts with "hd:\\", "hd:/" or "hd:" in any
// case, and otherwise the disc's file of that path. Backslashes become slashes.
int openfile(const char* name, unsigned int mode, HANDLE_def* handle) {
    char path[256];
    const char* prefixes[3] = {"hd:\\", "hd:/", "hd:"};
    int host = mode ^ 1;
    DVDFileInfo* info = &handle->dvd;
    int result;
    int length = 0;

    host &= 1;
    if (!host) {
        unsigned int i;
        for (i = 0; i <= 2; i++) {
            length = MyStrCmpi(name, prefixes[i]);
            if (length) {
                host = 1;
                break;
            }
        }
    }
    if (host) {
        FixSlash(path, name + length);
        result = openfile_plat(path, mode, &handle->file);
        if (!result)
            PCclose(handle->file);
        else
            handle->type = 3;
    } else {
        long entry;
        int k;
        char* p = path;

        for (k = 0; name[k]; k++) {
            if (name[k] == '\\')
                path[k] = '/';
            else
                path[k] = name[k];
        }
        p[k] = name[k];
        entry = DVDConvertPathToEntrynum(p);
        if (entry == -1) {
            result = 0;
        } else {
            result = DVDFastOpen(entry, info);
            if (!result)
                DVDClose(&handle->dvd);
        }
        if (result)
            handle->type = 2;
    }
    return result;
}

int closefile(HANDLE_def* handle) {
    int result = 0;

    if (handle->type == 3)
        result = PCclose(handle->file);
    else if (handle->type == 2)
        result = DVDClose((DVDFileInfo*)&handle->file);
    return result == 0;
}

static void QEndOp() {
    gCurRead.state = 5;
    AyncDVDCallback(0, 0);
}

// Runs on the read thread after each transfer: copies what it brought and starts the next one.
static void AyncDVDRead(DVDFileInfo *info) {
    int state = gCurRead.state;
    {
        READREQUEST *read = &gCurRead;
        if (state == 2) {
            char *head = read->temp;
            MEM_copy((void *)read->dest, read->misalign + head, read->headLength);
            read->offset += read->headLength;
            read->dest += read->headLength;
        } else if (state == 3) {
            DCInvalidateRange((void *)read->dest, read->destEndAligned - read->dest);
            read->offset += read->destEndAligned - read->dest;
            read->dest += read->destEndAligned - read->dest;
        } else if (state == 4) {
            int length = read->destEnd - read->dest;
            if (length > 16384)
                length = 16384;
            MEM_copy((void *)read->dest, read->temp, length);
            read->offset += length;
            read->dest += length;
        } else if (state == 1) {
            char *head = read->temp;
            MEM_copy((void *)read->dest, read->misalign + head, read->size);
            gCurRead.state = 1;
            QEndOp();
            return;
        }
    }
    {
        READREQUEST *read = &gCurRead;
        int dest = read->dest;
        if (dest == read->destAlignedUp) {
            int end = read->destEndAligned;
            if (dest < end) {
                gCurRead.state = 3;
                read->queued = DVDReadAsyncPrio(info, (void *)dest, end - dest, read->offset, AyncDVDCallback, 2);
                return;
            }
        }
    }
    {
        READREQUEST *read = &gCurRead;
        int end = read->destEnd;
        int dest = read->dest;
        if (end > dest) {
            int length = (end - dest + 31) & ~31;
            if (length > 16384)
                length = 16384;
            gCurRead.state = 4;
            read->queued += DVDReadAsyncPrio(info, read->temp, length, read->offset, AyncDVDCallback, 2);
            return;
        }
    }
    QEndOp();
}

static int StartNonAlignedAyncRead(DVDFileInfo* info, void* buffer, long offset, long size) {
    if (size == 0) {
        QEndOp();
        return 0;
    }
    gCurRead.size = size;
    gCurRead.offset = offset;
    gCurRead.dest = (int)buffer;
    gCurRead.destAlignedDown = gCurRead.dest & ~31;
    gCurRead.destAlignedUp = (gCurRead.dest + 31) & ~31;
    gCurRead.destEnd = gCurRead.dest + gCurRead.size;
    gCurRead.destEndAligned = gCurRead.destEnd & ~31;
    gCurRead.offsetAligned = gCurRead.offset & ~31;
    gCurRead.offsetAlignedUp = (gCurRead.offset + 31) & ~31;
    gCurRead.offsetEnd = gCurRead.offset + gCurRead.size;
    gCurRead.offsetEndAligned = gCurRead.offsetEnd & ~31;
    gCurRead.queued = 0;
    gCurRead.misalign = offset - gCurRead.offsetAligned;
    gCurRead.headLength = 32 - gCurRead.misalign;
    if (size < 32) {
        gCurRead.state = 1;
        gCurRead.queued = DVDReadAsyncPrio(info, gCurRead.temp, (gCurRead.offsetEnd - gCurRead.offsetAligned + 31) & ~31,
                                           gCurRead.offsetAligned, AyncDVDCallback, 2);
    } else if (gCurRead.misalign != 0) {
        gCurRead.state = 2;
        gCurRead.queued += DVDReadAsyncPrio(info, gCurRead.temp, (gCurRead.headLength + 31) & ~31,
                                            gCurRead.offsetAligned, AyncDVDCallback, 2);
    } else if (gCurRead.dest == gCurRead.destAlignedUp && gCurRead.dest < gCurRead.destEndAligned) {
        gCurRead.state = 3;
        gCurRead.queued = DVDReadAsyncPrio(info, (void*)gCurRead.dest, gCurRead.destEndAligned - gCurRead.dest,
                                           gCurRead.offset, AyncDVDCallback, 2);
    } else if (gCurRead.destEnd > gCurRead.dest) {
        int length = (gCurRead.destEnd - gCurRead.dest + 31) & ~31;
        if (length > 16384)
            length = 16384;
        gCurRead.state = 4;
        gCurRead.queued += DVDReadAsyncPrio(info, gCurRead.temp, length, gCurRead.offset, AyncDVDCallback, 2);
    }
    return gCurRead.size;
}

static void AyncDVDCallback(long, DVDFileInfo*) {
    OSSendMessage(&ReadFileThreadMsgQ, (void*)1, 1);
}

static void* ReadFileThreadFunc(void*) {
    void* message;

    for (;;) {
        HANDLE_def* handle;
        void* buffer;
        int offset;
        int size;
        long status;

        OSReceiveMessage(&ReadFileThreadMsgQ, &message, 1);
        // The calling thread fills it in. Only the reads through a volatile view give the original order; the two fields declared
        // so are needed for readfile's.
        volatile READREQUEST* request = &gCurRead;
        offset = request->requestOffset;
        handle = request->handle;
        size = request->requestSize;
        buffer = request->buffer;
        if (handle->type == 3) {
            PClseek(handle->file, offset, 0);
            PCread(handle->file, buffer, size);
        } else {
            StartNonAlignedAyncRead(&handle->dvd, buffer, offset, size);
            OSReceiveMessage(&ReadFileThreadMsgQ, &message, 1);
            while (gCurRead.state != 5) {
                AyncDVDRead(&handle->dvd);
                OSReceiveMessage(&ReadFileThreadMsgQ, &message, 1);
            }
        }
        for (;;) {
            status = DVDGetDriveStatus();
            if (status == 0 || status == 8 || status == 1)
                break;
            THREAD_yield(100);
        }
        iFILE_CommandCompleteCallback(1);
    }
}

int readfile(HANDLE_def* handle, void* buffer, int offset, int size) {
    gCurRead.handle = handle;
    gCurRead.buffer = buffer;
    gCurRead.requestOffset = offset;
    gCurRead.requestSize = size;
    OSSendMessage(&ReadFileThreadMsgQ, 0, 1);
    return 1;
}

int writefile(HANDLE_def* handle, void* buffer, int offset, int size) {
    if (handle->type == 3) {
        PClseek(handle->file, offset, 0);
        PCwrite(handle->file, buffer, size);
        return 1;
    }
    return -1;
}

int getfilesize(HANDLE_def* handle) {
    if (handle->type == 3) {
        int position = PClseek(handle->file, 0, 1);
        int size = PClseek(handle->file, 0, 2);

        PClseek(handle->file, position, 0);
        return size;
    }
    if (handle->type == 2)
        return handle->dvd.length;
    return 0;
}

int deletefile(const char*) {
    return -1;
}
