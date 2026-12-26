// The REAL timer thread: a message loop that runs the timer handlers until it
// is told to stop.
#include "EATimer.h"
#include <dolphin/os/OSMessage.h>
#include <dolphin/os/OSThread.h>

OSMessageQueue TimerThreadMsgQ;
void* TimerThreadMsgData[32];
OSThread TimerThread;
unsigned char TimerThreadStack[4096];
int TimesInited = 0;

static void* TimerThreadFunc(void*);

void ttInit() {
    if (TimesInited == 0) {
        OSCreateThread(&TimerThread, TimerThreadFunc, 0, TimerThreadStack + sizeof(TimerThreadStack),
                       sizeof(TimerThreadStack), 4, 1);
        OSInitMessageQueue(&TimerThreadMsgQ, TimerThreadMsgData, 32);
        OSResumeThread(&TimerThread);
    }
    TimesInited++;
}

void ttKill() {
    if (--TimesInited == 0)
        ttMsg((TIMERMSG)2);
}

void ttMsg(TIMERMSG message) {
    OSSendMessage(&TimerThreadMsgQ, (void*)message, 0);
}

static void* TimerThreadFunc(void*) {
    void* message = 0;
    while ((int)message != 2) {
        OSReceiveMessage(&TimerThreadMsgQ, &message, 1);
        if ((int)message == 0)
            ttDoTimerMsg();
        else if ((int)message == 1)
            ttDoVTimerMsg();
    }
    return 0;
}
