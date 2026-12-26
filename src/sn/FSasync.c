// AI-assisted C reconstruction of the GR8E69 SN asynchronous transfer code.
// See docs/research/sn-io.md.
typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;
typedef void (*FSCallback)(int);

void SNDVDRead_init(void);
void SNDVDReadAsync_next(void *data, int size);
void SNDVDReadSync_next(void *data, int size);
int SNQueryData(void);
void SNRead(void *data, int size);
void SNWrite(void *data, int size);
int OSDisableInterrupts(void);
int OSRestoreInterrupts(int enabled);
struct OSContext;
typedef void (*InterruptHandler)(short, struct OSContext *);
InterruptHandler __OSSetInterruptHandler(short interrupt, InterruptHandler handler);
u32 __OSUnmaskInterrupts(u32 mask);
int CompleteAsync(void);
static void PCrwSyncFSACK(void);

#define PI_CAUSE (*(volatile u32*)0xCC003000)
#define EXI2_CSR (*(volatile u32*)0xCC006828)
#define EXI2_CR (*(volatile u32*)0xCC006834)
#define BLOCK_SIZE 1024
#define MAX_READ (127 * BLOCK_SIZE)

typedef struct {
    u8 command;
    u8 reserved;
    u16 size;
    u32 unknown;
} FSHeader;

typedef struct {
    FSHeader header;
    int result;
} FSResult;

volatile int g_nRWasyncPhase = 0;
static FSCallback g_FSCBFunc = 0;
static int g_nEXI2TCCnt = 0;
int g_nDbgFsAsyncCnt = 0;

static int g_hHandle;
static u8 *g_pBuffer;
static volatile int g_nBlockCnt;
static volatile int g_nRemainderCnt;
static volatile u32 g_nTotalBytesRemaining;
static int g_bDoFSACK;
static int g_nFSLastError;
// Aligned receive buffer at 0x803feea0.
static FSResult g_FsResult __attribute__((aligned(32)));

void SNDVDWrite_init(int length);
void SNDVDWriteNoDMA_next(void *data, int length);

typedef struct {
    FSHeader header;
    u8 operation;
    u8 reserved[3];
    int handle;
    int offset;
    int length;
} FSReadRequest;

int PCwriteAsyncInit(void) {
    return -1;
}

static void DoFSReadHeader(int handle, void *buffer, int length, int offset) {
    FSReadRequest request;
    u8 *bytes = (u8 *)&request;
    int i;
    u16 n = 16;
    for (i = 0; i < sizeof(request); ++i) *bytes++ = 0;
    request.header.command = 9;
    request.header.size = n << 8;
    if (g_bDoFSACK)
        request.operation = 9;
    else
        request.operation = 11;
    request.handle = handle;
    request.offset = offset;
    request.length = length;
    SNDVDWrite_init(sizeof(request));
    SNDVDWriteNoDMA_next(&request, sizeof(request));
}

static void InitReadCounts(void) {
    u32 size = g_nTotalBytesRemaining > MAX_READ ? MAX_READ : g_nTotalBytesRemaining;
    g_nTotalBytesRemaining -= size;
    g_nRWasyncPhase = 2;
    g_nBlockCnt = size / BLOCK_SIZE;
    g_nRemainderCnt = size % BLOCK_SIZE;
}

static void PCreadAsyncNext(void) {
    u8 *data = g_pBuffer;
    int size;
    PI_CAUSE = 0x1000;
    InitReadCounts();
    if (g_nBlockCnt) {
        g_pBuffer += BLOCK_SIZE;
        size = BLOCK_SIZE;
        --g_nBlockCnt;
    } else {
        size = g_nRemainderCnt;
        g_nRemainderCnt = 0;
    }
    SNDVDRead_init();
    SNDVDReadAsync_next(data, size);
}

int PCreadAsyncInit(int handle, u8 *data, u32 length, FSCallback callback, u32 offset, int ack) {
    if (!((u32)data & 31) && !(length & 31)) {
        CompleteAsync();
        g_bDoFSACK = ack;
        g_FSCBFunc = callback;
        DoFSReadHeader(handle, data, length, offset);
        g_nTotalBytesRemaining = length;
        g_hHandle = handle;
        g_pBuffer = data;
        g_nRWasyncPhase = 1;
        return 0;
    }
    return -1;
}

static void ReadSyncNext(void) {
    u8 *data = g_pBuffer;
    int size;
    while (!SNQueryData()) {}
    PI_CAUSE = 0x1000;
    InitReadCounts();
    if (g_nBlockCnt) {
        --g_nBlockCnt;
        size = BLOCK_SIZE;
        g_pBuffer += BLOCK_SIZE;
    } else {
        size = g_nRemainderCnt;
        g_nRemainderCnt = 0;
    }
    SNDVDRead_init();
    SNDVDReadSync_next(data, size);
}

static inline void FinishBlocks(void) {
    while (--g_nBlockCnt != -1) {
        SNDVDReadSync_next(g_pBuffer, BLOCK_SIZE);
        g_pBuffer += BLOCK_SIZE;
    }
    if (g_nRemainderCnt) {
        SNDVDReadSync_next(g_pBuffer, g_nRemainderCnt);
        g_nRemainderCnt = 0;
    }
    EXI2_CSR = 0;
}

static void CompletePCreadAsync(void) {
    if (g_nRWasyncPhase == 1)
        ReadSyncNext();
    while (EXI2_CR & 1) {}
    FinishBlocks();
    while (g_nTotalBytesRemaining) {
        ReadSyncNext();
        FinishBlocks();
    }
    PCrwSyncFSACK();
}

static void PCrwAsyncFSACK(void) {
    FSResult *response = &g_FsResult;
    int size;
    while (!(size = SNQueryData())) {}
    SNRead(response, size);
    response->header.size = 0;
    g_nFSLastError = response->result;
    SNWrite(response, sizeof(FSHeader));
    g_nRWasyncPhase = 0;
    if (g_FSCBFunc) {
        g_FSCBFunc(g_nFSLastError);
        g_FSCBFunc = 0;
    }
    PI_CAUSE = 0x1000;
}

static void PCrwSyncFSACK(void) {
    FSResult *response = &g_FsResult;
    int size;
    if (g_bDoFSACK) {
        while (!(size = SNQueryData())) {}
        SNRead(response, size);
        g_nFSLastError = response->result;
        response->header.size = 0;
        SNWrite(response, sizeof(FSHeader));
        g_nRWasyncPhase = 0;
        if (g_FSCBFunc) {
            g_FSCBFunc(g_nFSLastError);
            g_FSCBFunc = 0;
        }
    }
    g_FSCBFunc = 0;
    EXI2_CSR = 8;
    PI_CAUSE = 0x1000;
    g_nRWasyncPhase = 0;
}

int CompleteAsync(void) {
    if (!g_nRWasyncPhase)
        return 0;
    if (g_nRWasyncPhase == 5)
        PCrwSyncFSACK();
    else
        CompletePCreadAsync();
    return g_nFSLastError;
}

void PCrwAsyncNextPh(u32 phase) {
    switch (phase) {
        case 1: PCreadAsyncNext(); break;
        case 2:
        case 4: ++g_nDbgFsAsyncCnt; break;
        case 3: break;
        case 5: PCrwAsyncFSACK(); break;
    }
}

static void EXI2TCHandler(short interrupt, struct OSContext *context) {
    u8 *data = g_pBuffer;
    int size;
    ++g_nEXI2TCCnt;
    EXI2_CSR = 0x88;
    if (!g_nRWasyncPhase)
        return;

    if (g_nBlockCnt) {
        if (g_nRWasyncPhase == 4) {
            g_pBuffer += 512;
            size = 512;
        } else {
            g_pBuffer += BLOCK_SIZE;
            size = BLOCK_SIZE;
        }
        --g_nBlockCnt;
    } else if (g_nRemainderCnt) {
        size = g_nRemainderCnt;
        g_nRemainderCnt = 0;
    } else {
        EXI2_CSR = 0;
        if (g_nTotalBytesRemaining) {
            if (g_nRWasyncPhase != 4)
                g_nRWasyncPhase = 1;
        } else if (g_bDoFSACK) {
            g_nRWasyncPhase = 5;
        } else {
            g_nRWasyncPhase = 0;
            g_nFSLastError = 0;
            if (g_FSCBFunc) {
                g_FSCBFunc(0);
                g_FSCBFunc = 0;
            }
        }
        return;
    }
    SNDVDReadAsync_next(data, size);
}

void SNInitEXI2TCHandler(void) {
    int enabled = OSDisableInterrupts();
    __OSSetInterruptHandler(16, EXI2TCHandler);
    __OSUnmaskInterrupts(0x8000);
    EXI2_CSR |= 8;
    EXI2_CSR &= ~4;
    OSRestoreInterrupts(enabled);
}
