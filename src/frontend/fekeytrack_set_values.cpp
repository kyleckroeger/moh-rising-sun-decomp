// AI-assisted reconstruction from GR8E69; see docs/research/feng-animation-lists.md.
#include "FEScript.h"
#include "FEColor.h"

// Inferred helper: both vector copies here are expanded in place, unlike FEVector3::operator=.
static inline void SetVector(FEVector3 &out, const FEVector3 &in) {
    out.x = in.x;
    out.y = in.y;
    out.z = in.z;
}

bool FEKeyTrack::SetKeyValueAt(long time, FEVector3 &value) {
    bool created = false;
    if (time == -1) {
        SetVector(*(FEVector3 *)&baseKey.value, value);
    } else {
        FEKeyNode *key = GetKeyAt(time);
        if (key->time != time) {
            key = CreateKeyAt(time);
            created = true;
        }
        FEVector3 delta = value - *(FEVector3 *)&baseKey.value;
        SetVector(*(FEVector3 *)&key->value, delta);
    }
    flags &= 0x7f;
    return created;
}

bool FEKeyTrack::SetKeyValueAt(long time, FEColor &value) {
    bool created = false;
    if (time == -1) {
        *(FEColor *)&baseKey.value = value;
    } else {
        FEKeyNode *key = GetKeyAt(time);
        if (key->time != time) {
            key = CreateKeyAt(time);
            created = true;
        }
        FEColor delta = value - *(FEColor *)&baseKey.value;
        *(FEColor *)&key->value = delta;
    }
    flags &= 0x7f;
    return created;
}
