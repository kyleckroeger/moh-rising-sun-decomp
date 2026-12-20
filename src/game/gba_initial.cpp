// AI-assisted GR8E69 reconstruction. See docs/Frontend.md.
#include "GbaThread.h"

extern "C" void *memset(void *, int, unsigned int);
extern int VersionNumber;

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
