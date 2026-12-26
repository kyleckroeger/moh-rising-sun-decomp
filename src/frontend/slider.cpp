// slider.cpp: a slider whose position follows its FEng script's position track. See docs/research/frontend-screens.md
// and docs/research/frontend-popup-list.md.
#include "VolumeKnobs.h"
#include "FEScript.h"
#include "FEHash.h"

// Inferred helper: a member by member copy keeps the values in float registers.
static inline void Copy(CSliderVector &to, const CSliderVector &from) { to.x = from.x; to.y = from.y; to.z = from.z; }
void CSlider::Initialize(FEObject *object) {
    FEScript *script = object->FindScript(FEHashUpper("MinMax"));
    FEKeyTrack *track = script->FindTrack((FEKeyTrack_Indices)2);
    Copy(vectorA, *(CSliderVector *)&track->baseKey.value);
    FEKeyNode *key = track->GetKeyAt(20);
    Copy(vectorB, *(CSliderVector *)&key->value);
    *(FEObject **)unknown00 = object;
}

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
