// AI-assisted GR8E69 reconstruction. See docs/research/frontend-menu-events.md.
#include "FEngObjects.h"
#include "GameSettings.h"
#include <stdio.h>
extern "C" int strcasecmp(const char *, const char *);
void DebugMsg(const char *, ...);

void PackageHandler::SetObjectString(FEPackage *package, const char *name, const char *value) {
    FEStringObject *object = (FEStringObject *)package->FindObjectByName(name);
    if (!object) DebugMsg("Unmatched Feng object:%s", name);
    else {
        object->text = value;
        object->flags |= 0x400000;
    }
}

void PackageHandler::SetObjectString(FEPackage *package, const char *name, FEWideString *value) {
    FEStringObject *object = (FEStringObject *)package->FindObjectByName(name);
    if (!object) DebugMsg("Unmatched Feng object:%s", name);
    else {
        object->text = value->text;
        object->flags |= 0x400000;
    }
}

void PackageHandler::SetObjectString(FEPackage *package, const char *name, const unsigned short *value) {
    FEStringObject *object = (FEStringObject *)package->FindObjectByName(name);
    if (!object) DebugMsg("Unmatched Feng object:%s", name);
    else {
        object->text = (const short *)value;
        object->flags |= 0x400000;
    }
}

void PackageHandler::EnableButton(FEObject *object) { ((FEStringObject *)object)->flags &= ~0x04000000; }
void PackageHandler::DisableButton(FEObject *object) { ((FEStringObject *)object)->flags |= 0x04000000; }
void PackageHandler::EnableButton(FEPackage *package, const char *name) {
    FEObject *object = package->FindObjectByName(name);
    if (!object) DebugMsg("Unmatched Feng object:%s", name);
    else EnableButton(object);
}
void PackageHandler::DisableButton(FEPackage *package, const char *name) {
    FEObject *object = package->FindObjectByName(name);
    if (!object) DebugMsg("Unmatched Feng object:%s", name);
    else DisableButton(object);
}
