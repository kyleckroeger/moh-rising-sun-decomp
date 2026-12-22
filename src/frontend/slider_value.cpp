// AI-assisted reconstruction from GR8E69; see docs/research/frontend-popup-list.md.
#include "VolumeKnobs.h"
#include "FEScript.h"
// Inferred helpers: vector arithmetic returning by value.
static inline FEVector3 Scale(const FEVector3 &v, float s) { return FEVector3(v.x * s, v.y * s, v.z * s); }
static inline FEVector3 Add(const FEVector3 &a, const FEVector3 &b) {
    return FEVector3(a.x + b.x, a.y + b.y, a.z + b.z);
}
void CSlider::SetValue(float position) {
    FEKeyTrack *track = object->currentScript->FindTrack((FEKeyTrack_Indices)2);
    value = position;
    FEVector3 at = Add((FEVector3 &)vectorA, Scale((FEVector3 &)vectorB, position));
    track->SetKeyValueAt(-1, at);
    object->flags |= 0x400000;
}
