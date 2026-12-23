// AI-assisted GR8E69 reconstruction; see docs/research/frontend-screens.md.
#include "FEngObjects.h"
#include <stdio.h>

// The Show script name is shared with SetGroupShowOnly in packageHandler.cpp.
static const struct { char name[8]; } show __attribute__((section(".rodata.show"))) = {"Show"};
extern "C" int strcasecmp(const char *, const char *);

int PackageHandler::GetObjectListIndex(char *prefix) {
    char name[64];
    int i = 1;
    do {
        sprintf(name, "%s%d", prefix, i);
        FEObject *object = package->FindObjectByName(name);
        if (object && object->currentScript && !strcasecmp(object->currentScript->name, show.name)) break;
        ++i;
    } while (true);
    return i;
}
