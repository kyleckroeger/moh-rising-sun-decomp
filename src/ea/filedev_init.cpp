// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-runtime.md.
struct OSThread;
extern OSThread ReadFileThread;
extern char* ReadFileThreadStack;
extern int ReadFileThreadStackSize;
extern char ReadFileThreadMsgQ[];
extern void* ReadFileThreadMsgData[32];
void* ReadFileThreadFunc(void*);

extern "C" {
int OSCreateThread(OSThread*, void* (*)(void*), void*, void*, unsigned long, int, unsigned short);
void OSInitMessageQueue(void*, void**, int);
int OSResumeThread(OSThread*);
void PCinit();
}

void initfiledev() {
    OSCreateThread(&ReadFileThread, ReadFileThreadFunc, 0, ReadFileThreadStack + ReadFileThreadStackSize,
                   ReadFileThreadStackSize, 2, 1);
    OSInitMessageQueue(&ReadFileThreadMsgQ, ReadFileThreadMsgData, 32);
    OSResumeThread(&ReadFileThread);
    PCinit();
}
