// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "PackageHandlers.h"
#include "FEngine.h"
#include <stdio.h>

// Local to handlerMPBots.cpp in the target.
extern char temp[64];
static const char show[8] __attribute__((section(".rodata.show"))) = "Show";

int HandlerMPBots::WhichFlag(int index) {
    sprintf(temp, "Flag%c1", 'A' + (signed char)index);
    FEObject *flag = package->FindObjectByName(temp);
    if (flag && flag->currentScript->hash == FEHashUpper(show))
        return 0;
    return 1;
}
