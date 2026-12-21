// AI-assisted GR8E69 reconstruction. See docs/Frontend.md.
#include "GbaThread.h"

extern "C" void *memset(void *, int, unsigned int);
void *GbaThreadMain(void *);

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
