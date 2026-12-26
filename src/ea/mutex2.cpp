// EA's mutexes on OS mutexes. Destroying one poisons its first word.
#include "EACore.h"
#include <dolphin/os/OSMutex.h>

extern "C" {
int MUTEX_create(MUTEX* mutex) {
    OSInitMutex((OSMutex*)mutex->mutex);
    return 1;
}

void MUTEX_destroy(MUTEX* mutex) {
    MEM_fill(mutex, 0xdeadbeef, 4);
}

void MUTEX_lock(MUTEX* mutex) {
    OSLockMutex((OSMutex*)mutex->mutex);
}

void MUTEX_unlock(MUTEX* mutex) {
    OSUnlockMutex((OSMutex*)mutex->mutex);
}
}
