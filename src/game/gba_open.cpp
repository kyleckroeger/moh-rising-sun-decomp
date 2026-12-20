// AI-assisted GR8E69 reconstruction. See docs/Frontend.md.
#include "GbaThread.h"

extern "C" int memcmp(const void *, const void *, unsigned int);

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
