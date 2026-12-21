// AI-assisted default FEGameInterface callbacks. See docs/Frontend.md.
#include "ShellManager.h"
#include "FEngMath.h"

int FEGameInterface::UnloadUnreferencedLibrary(FEPackage *) {
    return 0;
}

void FEGameInterface::RenderObjectList(FEObjectListEntry *objects, unsigned long count) {
    if (count) {
        do {
            --count;
            RenderObject((FEObject *)objects[count].object);
        } while (count);
    }
}

void FEGameInterface::DrawMousePointer(FEMouse &) {}

int FEGameInterface::DoesPointTouchObject(float, float, FEObject *) {
    return 0;
}

int FEGameInterface::SetCellData(FECodeListBox *, unsigned long, unsigned long) {
    return 0;
}

void FEGameInterface::OutputWarning(const char *, FEng_WarningLevel) {}
void FEGameInterface::DebugMessageBeginUpdate() {}
void FEGameInterface::DebugMessageEndUpdate() {}
