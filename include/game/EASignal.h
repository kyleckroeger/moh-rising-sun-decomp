#ifndef EASIGNAL_H
#define EASIGNAL_H
#include <dolphin/os/OSMessage.h>

/* inferred layout: a message queue with one slot */
struct SIGNAL {
    int unknown00;
    OSMessageQueue queue;
    void* message[1];
};

#endif
