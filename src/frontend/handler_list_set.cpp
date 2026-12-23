// AI-assisted GR8E69 reconstruction; see docs/research/frontend-screens.md.
#include "FEngObjects.h"
#include <stdio.h>

// Both script names are shared with SetGroupShowOnly in packageHandler.cpp.
static const struct { char name[8]; } show __attribute__((section(".rodata.show"))) = {"Show"};
static const struct { char name[8]; } hide __attribute__((section(".rodata.hide"))) = {"Hide"};

int PackageHandler::SetObjectListIndex(char *prefix, unsigned int index) {
    char name[64];
    sprintf(name, "%s%d", prefix, index);
    int i = 1;
    if (!package->FindObjectByName(name)) return -1;
    do {
        sprintf(name, "%s%d", prefix, i);
        if (SetScript(package, name, hide.name)) break;
        ++i;
    } while (true);
    sprintf(name, "%s%d", prefix, index);
    SetScript(package, name, show.name);
    return 0;
}
