// FEPackage.cpp: a package's objects, resources and library references.
#include "FEngObjects.h"
#include "FEMessageResponse.h"
#include <string.h>

int PackageInitStateCB::Callback(FEObject *object) {
    object->SetCurrentScript(object->FindScript(0x1744b3));
    object->currentScript->time = 0;
    object->flags |= 0x03c00000;
    return 1;
}
