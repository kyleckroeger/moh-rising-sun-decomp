// FEObject.cpp's SetPosition: its second part. See FEObject.cpp for why the file is in parts.
#include "FEngine.h"
#include "FEScript.h"

bool Close(float, float, float); // Private to the original file.
// Inferred helper: sets the components in x, y, z order; the FEVector3 constructor stores them the other way round.
static inline void SetVector(FEVector3 &out, float x, float y, float z) {
    out.x = x;
    out.y = y;
    out.z = z;
}
// Inferred helper: true when all three components agree within the tolerance.
static inline bool Same(const FEVector3 &a, const FEVector3 &b) {
    if (!(Close(a.x, b.x, 0.000001f) && Close(a.y, b.y, 0.000001f))) return false;
    return Close(a.z, b.z, 0.000001f);
}
void FEObject::SetPosition(const FEVector3 &value, bool relative) {
    if (type > 255) return;
    if (relative) {
        FEVector3 zero;
        SetVector(zero, 0.0f, 0.0f, 0.0f);
        if (Same(value, zero) != true) flags |= 0x400000;
    } else if (!Same(value, ((FEObjData *)data)->position)) flags |= 0x400000;
    SetTrackValue((FEKeyTrack_Indices)2, value, relative);
}
