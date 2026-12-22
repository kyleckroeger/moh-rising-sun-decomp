// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#include "FEScript.h"
// Inferred helper: the vector copies here are expanded in place, unlike FEVector3::operator=.
static inline void SetVector(FEVector3 &out, const FEVector3 &in) {
    out.x = in.x;
    out.y = in.y;
    out.z = in.z;
}
void FEObject::SetTrackValue(FEKeyTrack_Indices index, const FEVector3 &value, bool relative) {
    for (FEScript *script = (FEScript *)scriptList.head; script; script = (FEScript *)script->next) {
        FEKeyTrack *track = script->FindTrack(index);
        if (track) {
            if (relative) *(FEVector3 *)&track->baseKey.value += value;
            else SetVector(*(FEVector3 *)&track->baseKey.value, value);
            track->flags &= 0x7f;
        }
    }
    if (relative) *(FEVector3 *)(data + GetDataOffset(index)) += value;
    else SetVector(*(FEVector3 *)(data + GetDataOffset(index)), value);
}
