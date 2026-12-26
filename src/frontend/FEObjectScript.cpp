// FEObject.cpp's script selection, data layout and cloning, with the file's globals: its third part. See FEObject.cpp
// for why the file is in parts.
#include "FESlotPool.h"
#include "FEImage.h"
#include "FEColoredImage.h"
#include "FEImageData.h"
#include "FEngine.h"
#include "FEScript.h"
#include "FEMessageResponse.h"
#include "FEngInterpolation.h"
#include <string.h>

FEObjectDestructorCallback *FEObject::pDestructorCallback = 0;
static FEMultiPool ObjDataPool;
// Data for the object type with the most of it.
static FEColoredImageData MaximumObjData;

void FEObject::SetScript(unsigned long hash, bool restart) { SetScript(FindScript(hash), restart); }
void FEObject::SetScript(FEScript *script, bool restart) {
    if (restart || script != currentScript) {
        SetCurrentScript(script);
        currentScript->time = 0;
    }
}

long FEObject::GetDataOffset(FEKeyTrack_Indices index) {
    switch (index) {
    case 0: return 0;
    case 1: return 16;
    case 2: return 28;
    case 3: return 40;
    case 4: return 56;
    case 5: return 68;
    case 6: return 76;
    case 7: return 84;
    case 8: return 100;
    case 9: return 116;
    case 10: return 132;
    }
    return 0;
}
FEObject *FEObject::Clone(bool deep) {
    return new ("source/FEngine/FEObject.cpp:633") FEObject(*this, deep);
}
