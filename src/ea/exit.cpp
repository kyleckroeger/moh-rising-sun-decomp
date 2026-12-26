// REAL exit handlers: up to 64 functions, run in reverse order of slot on
// restore or exit.
#include "EACore.h"
#include <stdlib.h>

extern "C" {
static void (*exitfunctions[64])(void) = { 0 };

void REAL_restore(void) {
    for (int i = 63; i >= 0; i--) {
        if (exitfunctions[i])
            exitfunctions[i]();
        exitfunctions[i] = 0;
    }
}

void REAL_exit(void) {
    REAL_restore();
    exit(0);
}

void REAL_addexit(void (*callback)(void)) {
    int i;
    for (i = 0; i < 64; i++) {
        if (exitfunctions[i] == callback)
            return;
    }
    for (i = 0; i < 64; i++) {
        if (exitfunctions[i] == 0) {
            exitfunctions[i] = callback;
            break;
        }
    }
}

void REAL_removeexit(void (*callback)(void)) {
    for (int i = 0; i < 64; i++) {
        if (exitfunctions[i] == callback) {
            exitfunctions[i] = 0;
            break;
        }
    }
}
}
