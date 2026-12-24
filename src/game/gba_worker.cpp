// AI-assisted GR8E69 reconstruction. See docs/Frontend.md.
#include "GbaThread.h"

// SDK bus clock word in the OS low-memory block.
unsigned int __OSBusClock __attribute__((address(0x800000f8)));

extern "C" {
int OSReceiveMessage(OSMessageQueue *, OSMessage *, long);
long long OSGetTime();
long GBAReset(long, u8 *);
long GBAJoyBoot(long, long, long, u8 *, long, u8 *);
unsigned long SIProbe(long);
}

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
