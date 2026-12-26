// AI-assisted reconstruction from GR8E69 GBA.cpp: each controller port's GBA link thread. Names of the functions,
// GbaThreadParam and the globals are symbols; members are inferred from what these functions do with them. See
// docs/Frontend.md.
#include <string.h>

// Scoped views of the SDK types these functions use; the SDK's os.h does not build with this compiler.
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned int u32;
typedef long s32;
typedef void *OSMessage;
struct OSContext;
struct OSThread { u8 unknown_0[792]; } __attribute__((aligned(8)));
struct OSAlarm { u8 unknown_0[40]; };
struct OSMessageQueue { u8 unknown_0[32]; };
typedef void (*OSAlarmHandler)(OSAlarm *, OSContext *);
extern "C" {
void GBAInit(void);
s32 GBAGetStatus(s32 chan, u8 *status);
s32 GBARead(s32 chan, u8 *dst, u8 *status);
s32 GBAWrite(s32 chan, u8 *src, u8 *status);
void OSCreateAlarm(OSAlarm *);
void OSSetAlarm(OSAlarm *, long long, OSAlarmHandler);
OSThread *OSGetCurrentThread(void);
long OSResumeThread(OSThread *);
long OSSuspendThread(OSThread *);
int OSDisableInterrupts(void);
int OSRestoreInterrupts(int);
void OSInitMessageQueue(OSMessageQueue *, OSMessage *, long);
int OSSendMessage(OSMessageQueue *, OSMessage, long);
long GBAReset(s32 chan, u8 *status);
long GBAJoyBoot(long, long, long, u8 *, long, u8 *);
unsigned long SIProbe(long);
int OSReceiveMessage(OSMessageQueue *, OSMessage *, long);
long long OSGetTime(void);
int OSCreateThread(OSThread *, void *(*)(void *), void *, void *, u32, long, unsigned short);
unsigned long OSGetTick(void);
}
// What each side knows about a link, compared whole by the open handshake. Name inferred.
struct SGbaContext {
    u8 created;  // +0x0
    u8 chan;     // +0x1
    u8 unknown_2;
    u8 valid;    // +0x3
    u32 hostId;  // +0x4
    u32 session; // +0x8
    u32 unknown_c;
    u8 unknown_10[16];
};
struct GbaThreadParam;
typedef void (*GbaThreadCallback)(GbaThreadParam *, void *);
struct GbaThreadParam {
    OSMessageQueue queue;       // +0x000
    OSMessage message;          // +0x020
    GbaThreadCallback callback; // +0x024
    SGbaContext context;        // +0x028
    u32 lastSession;            // +0x048
    unsigned char *program;     // +0x04c
    long programSize;           // +0x050
    int deviceType;             // +0x054
    unsigned long probe;
    int versionPending;         // +0x05c, cleared for the matching version word.
    u8 response[4];
    int initialCode;            // +0x064; the word the cartridge sent.
    u8 data[512];               // +0x068; copied from the shared buffer.
    s8 chan;                    // +0x268
    u8 busy;
    u8 cancel;
    u8 state;                   // +0x26b
    u8 status;                  // +0x26c
    u8 unknown_26d;
    u8 sent;
    u8 initialCodeRead;         // +0x26f
    u8 linked;                  // +0x270
    u8 unknown_271[3];
};
typedef char GbaContextSize[sizeof(SGbaContext) == 32 ? 1 : -1];
typedef char GbaThreadSize[sizeof(GbaThreadParam) == 628 ? 1 : -1];

extern "C" int PADReset(u32);
void GBAComms_ResetPacketCounter();

long HostID;
GbaThreadParam Param[4];
SGbaContext GbaContext[4];
OSThread Thread[4];
unsigned char ThreadStack[4][4096];
u8 InputValid[4];
u32 InputData[4];
u8 Pos[512];
long SESSION_ID;
unsigned int gPacketCounter;
int VersionNumber = 0x49484f4d; // "IHOM"

void GbaThreadInitGbaContext(GbaThreadParam *p, int mode) {
    SGbaContext *context = &GbaContext[p->chan];
    memset(context, 0, sizeof(*context));
    if (!mode)
        context->created = 1;
    context->chan = p->chan;
    context->valid = 1;
    context->hostId = HostID;
}

struct ThreadAlarm {
    OSAlarm alarm;
    OSThread *thread;
};
void GbaThreadAlarmHandler(OSAlarm *alarm, OSContext *) {
    OSResumeThread(((ThreadAlarm *)alarm)->thread);
}

void GbaThreadSleep(long long ticks) {
    ThreadAlarm a;
    OSCreateAlarm(&a.alarm);
    a.thread = OSGetCurrentThread();
    int state = OSDisableInterrupts();
    OSSetAlarm(&a.alarm, ticks, GbaThreadAlarmHandler);
    OSSuspendThread(a.thread);
    OSRestoreInterrupts(state);
}

long GbaThreadReadInitialCode(GbaThreadParam *p) {
    long result = GBAGetStatus(p->chan, &p->status);
    if (result)
        return result;
    if (p->status != 0x28)
        return 1;
    int code;
    result = GBARead(p->chan, (u8 *)&code, &p->status);
    if (result)
        return result;
    p->initialCode = code;
    p->initialCodeRead = 1;
    return 0;
}

long GbaThreadWriteInitialCode(GbaThreadParam *p) {
    long result = GBAGetStatus(p->chan, &p->status);
    if (result)
        return result;
    if (p->status != 0x20)
        return 1;
    result = GBAWrite(p->chan, (u8 *)&VersionNumber, &p->status);
    if (result)
        return result;
    result = GBAGetStatus(p->chan, &p->status);
    if (result)
        return result;
    if (p->status != 0x30)
        return 1;
    return 0;
}

long GbaThreadReadContext(GbaThreadParam *p) {
    int command;
    if (GbaThreadReadInitialCode(p))
        goto fail;
    // The peer may send the version or the four-character code BORK.
    if (p->initialCode != VersionNumber) {
        if (p->initialCode != 0x424f524b)
            goto fail;
    } else {
        p->versionPending = 0;
    }
    if (GbaThreadWriteInitialCode(p))
        goto fail;
    command = 0x60000000;
    if (GBAWrite(p->chan, (u8 *)&command, &p->status) || (p->status & 0x30) != 0x30)
        goto fail;
    for (int i = 0; i < 32; i += 4) {
        if (GBAGetStatus(p->chan, &p->status) || p->status != 0x38)
            goto fail;
        if (GBARead(p->chan, (u8 *)&p->context + i, &p->status) || (p->status & 0x30) != 0x30)
            goto fail;
    }
    return 0;
fail:
    return 1;
}

// SDK bus clock word in the OS low-memory block.
unsigned int __OSBusClock __attribute__((address(0x800000f8)));
// Same arithmetic as the SDK's OSMillisecondsToTicks.
#define MILLISECONDS(ms) ((ms) * (__OSBusClock / 4 / 1000))
void *GbaThreadMain(void *arg) {
    GbaThreadParam *p = (GbaThreadParam *)arg;
    OSMessage message;
    int command;
    long result;
    for (;;) {
        result = OSReceiveMessage(&p->queue, &message, 0);
        if (!result) {
            p->busy = 0;
            OSReceiveMessage(&p->queue, &message, 1);
            p->cancel = 0;
        }
        if (message == (OSMessage)1)
            return 0;
        if (message == (OSMessage)7 && !p->program)
            message = (OSMessage)8;
        p->busy = 1;
        p->sent = 0;
        int offset = 0;
        int step = 0;
        long long timeout;
        switch ((unsigned long)message) {
        case 3:
            timeout = MILLISECONDS(500);
            break;
        case 5:
        case 10:
            timeout = MILLISECONDS(500);
            break;
        default:
            timeout = MILLISECONDS(1000);
            break;
        }
        long long start = OSGetTime();
        goto poll;
    retry:
        GbaThreadSleep(MILLISECONDS(15));
    poll:
        if (p->cancel) {
            p->state = 3;
            p->linked = 0;
            continue;
        }
        if (OSGetTime() - start > timeout) {
            if (result != 3)
                result = 1;
            goto fail;
        }
        switch ((unsigned long)message) {
        case 2:
            p->linked = 0;
            p->state = GBAReset(p->chan, &p->status);
            continue;
        case 3:
            p->linked = 0;
            if (!GBAReset(p->chan, &p->status)) {
                result = 3;
                goto retry;
            }
            p->state = 0;
            break;
        case 4:
            p->linked = 0;
            result = GBAGetStatus(p->chan, &p->status);
            if (result)
                goto fail;
            if (p->status & 2)
                goto poll;
            if (step == 1) {
                p->state = 0;
                continue;
            }
            command = 0x50000000;
            result = GBAWrite(p->chan, (u8 *)&command, &p->status);
            if (result)
                goto fail;
            ++step;
            goto poll;
        case 5:
            // Send the command and context, then receive the reply in four-byte chunks.
            result = GBAGetStatus(p->chan, &p->status);
            if (result)
                goto fail;
            if ((p->status & 0x30) != 0x30) {
            invalid:
                if (!result)
                    result = 3;
            fail:
                p->state = result;
                p->linked = 0;
                continue;
            }
            if (step <= 8) {
                if (p->status & 2)
                    goto poll;
                u8 *word;
                if (!step) {
                    command = 0x30000000;
                    word = (u8 *)&command;
                } else {
                    word = (u8 *)&GbaContext[p->chan] + (step - 1) * 4;
                }
                result = GBAWrite(p->chan, word, &p->status);
                if (result)
                    goto fail;
                if ((p->status & 0x30) != 0x30)
                    goto invalid;
                ++step;
                goto poll;
            }
            if (!(p->status & 8))
                goto poll;
            result = GBARead(p->chan, (u8 *)&p->context + offset, &p->status);
            if (result)
                goto fail;
            if ((p->status & 0x30) != 0x30)
                goto invalid;
            offset += 4;
            if (offset != 32)
                goto poll;
            p->state = 0;
            p->linked = 1;
            continue;
        case 6:
            p->linked = 0;
            result = 1;
            p->versionPending = 1;
            p->initialCodeRead = 0;
            p->probe = SIProbe(p->chan);
            if (p->probe == 128)
                goto retry;
            if (p->probe == 0x40000) {
                p->deviceType = p->probe;
                p->state = 0;
            } else {
                if (p->probe != 8 && p->probe != 64)
                    p->deviceType = p->probe;
                p->state = 1;
            }
            continue;
        case 7:
            p->linked = 0;
            p->initialCodeRead = 0;
            p->versionPending = 1;
            result = GBAJoyBoot(p->chan, p->chan * 2, 2, p->program, p->programSize, &p->status);
            if (!result) {
                GbaThreadInitGbaContext(p, 0);
                message = (OSMessage)8;
                start = OSGetTime();
                goto poll;
            }
            if (result != 3)
                goto retry;
            if ((p->status & 10) == 10) {
                if ((p->status & 0x30) != 0x10) {
                    int word;
                    GBARead(p->chan, (u8 *)&word, &p->status);
                }
                goto retry;
            }
            goto readContext;
        case 8:
            p->linked = 0;
            p->initialCodeRead = 0;
            p->versionPending = 1;
            result = GBAReset(p->chan, &p->status);
            if (result)
                goto retry;
        readContext:
            if (GbaThreadReadContext(p))
                goto retry;
            p->callback(p, message);
            continue;
        case 10:
            // Exchange the command and acknowledgement before sending the 512-byte buffer.
            if (!step) {
                if (!p->linked) {
                    p->state = 1;
                    continue;
                }
                command = 0x10000000;
                result = GBAWrite(p->chan, (u8 *)&command, &p->status);
                if (result)
                    goto fail;
                if ((p->status & ~2) != 0x30)
                    goto invalid;
                step = 1;
                goto poll;
            }
            if (step == 1) {
                result = GBAGetStatus(p->chan, &p->status);
                if (result)
                    goto fail;
                if ((p->status & 0x30) != 0x30)
                    goto invalid;
                if ((p->status & 10) != 8)
                    goto poll;
                result = GBARead(p->chan, p->response, &p->status);
                if (result)
                    goto fail;
                if (p->response[0] != 0x20 || (p->status & 0x30) != 0x30)
                    goto invalid;
                step = 2;
                goto poll;
            }
            result = GBAGetStatus(p->chan, &p->status);
            if (result)
                goto fail;
            if ((p->status & ~2) != 0x30)
                goto invalid;
            if (p->status != 0x30)
                goto poll;
            if (step == 130) {
                p->state = 0;
                p->sent = 1;
                continue;
            }
            result = GBAWrite(p->chan, p->data + (step - 2) * 4, &p->status);
            if (result)
                goto fail;
            if ((p->status & ~2) != 0x30)
                goto invalid;
            ++step;
            goto poll;
        }
    }
}

void GbaThreadInit(long chan, GbaThreadParam *p, OSThread *thread, unsigned char *stack,
                   unsigned long size, long priority, GbaThreadCallback callback, unsigned char *arg, long value) {
    memset(p, 0, sizeof(*p));
    p->chan = chan;
    p->callback = callback;
    p->program = arg;
    p->programSize = value;
    OSInitMessageQueue(&p->queue, &p->message, 1);
    OSCreateThread(thread, GbaThreadMain, p, stack, size, priority, 0);
    OSResumeThread(thread);
}

void OpenCallback(GbaThreadParam *p, void *) {
    int failed = 1;
    int retry = 0;
    p->state = 3;
    p->linked = 0;
    u32 session = p->context.session;
    p->context.session = GbaContext[p->chan].session;
    if (!p->context.created) {
        if (!p->context.valid) {
            GbaThreadInitGbaContext(p, 1);
            GbaContext[p->chan].unknown_2 = p->context.unknown_2;
            GbaContext[p->chan].unknown_c = p->context.unknown_c;
            p->lastSession = SESSION_ID;
            GbaContext[p->chan].session = SESSION_ID;
            OSSendMessage(&p->queue, (OSMessage)5, 1);
        } else {
            if (!memcmp(&p->context, &GbaContext[p->chan], sizeof(SGbaContext)) &&
                (session == GbaContext[p->chan].session || session == p->lastSession)) {
                GbaContext[p->chan].session = session;
                p->lastSession = session;
                failed = 0;
            }
            if (failed) {
                retry = 1;
                OSSendMessage(&p->queue, (OSMessage)4, 1);
            }
        }
    } else {
        u8 flag = p->context.unknown_2;
        u32 field = p->context.unknown_c;
        p->context.unknown_2 = GbaContext[p->chan].unknown_2;
        p->context.unknown_c = GbaContext[p->chan].unknown_c;
        if (!memcmp(&p->context, &GbaContext[p->chan], sizeof(SGbaContext)) &&
            (session == GbaContext[p->chan].session || session == p->lastSession)) {
            GbaContext[p->chan].session = session;
            p->lastSession = session;
            failed = 0;
            GbaContext[p->chan].unknown_2 = flag;
            GbaContext[p->chan].unknown_c = field;
        }
        if (failed)
            OSSendMessage(&p->queue, (OSMessage)3, 1);
    }
    if (!failed || retry) {
        u32 next, received;
        if (GBAGetStatus(p->chan, &p->status) || p->status != 0x30)
            return;
        if (retry)
            next = session;
        else {
            next = OSGetTick();
            GbaContext[p->chan].session = next;
        }
        if (GBAWrite(p->chan, (u8 *)&next, &p->status) || (p->status & 0x30) != 0x30)
            return;
        if (GBAGetStatus(p->chan, &p->status) || p->status != 0x38)
            return;
        failed = GBARead(p->chan, (u8 *)&received, &p->status);
        if (!retry && !failed && next == received && (p->status & 0x30) == 0x30) {
            p->lastSession = next;
            p->linked = 1;
            p->state = 0;
        }
    }
}

void GBAComms_Init() {
    GBAInit();
    unsigned long now = OSGetTick();
    HostID = now;
    for (int i = 0; i < 4; ++i)
        GbaThreadInit(i, &Param[i], &Thread[i], ThreadStack[i] + 4096, 4096, 8, OpenCallback, 0, 0);
    GBAComms_ResetPacketCounter();
    unsigned long session = OSGetTick();
    SESSION_ID = session;
}

void GBAComms_IncPacketCounter() { ++gPacketCounter; }

void GBAComms_ResetPacketCounter() { gPacketCounter = OSGetTick() & 15; }

unsigned int GBAComms_GetPacketCounter() { return gPacketCounter; }

u8 *GBAComms_GetCommsBuffer() { return Pos; }

struct PADStatus {
    unsigned short button;
    u8 unknown02[8];
    s8 err;
    u8 unknown0b;
};
void GBAComms_Loop(PADStatus *pads) {
    u32 reset = 0;
    for (int i = 0; i < 4; ++i) {
        if (!Param[i].busy) {
            if (Param[i].deviceType == 0x40000) {
                switch (Param[i].state) {
                case 0:
                    if (!Param[i].linked) {
                        OSSendMessage(&Param[i].queue, (OSMessage)7, 1);
                    } else {
                        memcpy(Param[i].data, Pos, sizeof(Param[i].data));
                        OSSendMessage(&Param[i].queue, (OSMessage)10, 1);
                    }
                    break;
                // The original tests state 3 separately despite the identical actions.
                case 3:
                    Param[i].deviceType = 0;
                    break;
                default:
                    Param[i].deviceType = 0;
                    break;
                }
            } else if (!Param[i].deviceType) {
                OSSendMessage(&Param[i].queue, (OSMessage)6, 1);
            } else {
                switch (pads[i].err) {
                case 0:
                    InputValid[i] = 1;
                    InputData[i] = pads[i].button;
                    break;
                case -1:
                    Param[i].deviceType = 0;
                    reset |= 0x80000000u >> i;
                    break;
                }
            }
        }
    }
    if (reset)
        PADReset(reset);
    u8 status;
    if (GBAGetStatus(1, &status) == 1) {
        GBAInit();
        unsigned long host = OSGetTick();
        HostID = host;
        unsigned long session = OSGetTick();
        SESSION_ID = session;
    }
}
