// AI-assisted GR8E69 reconstruction; see docs/research/frontend-screens.md.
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
