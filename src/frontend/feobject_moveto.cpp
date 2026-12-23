// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#include "FEngInterpolation.h"
// Inferred inline helpers.
static inline void Assign(FEVector2 &out, const FEVector2 &in) { out.x = in.x; out.y = in.y; }
static inline void Assign(FEVector3 &out, const FEVector3 &in) { out.x = in.x; out.y = in.y; out.z = in.z; }
static inline FEVector2 Subtract(const FEVector2 &a, const FEVector2 &b) { return FEVector2(a.x - b.x, a.y - b.y); }
static inline void Assign(FEQuaternion &out, const FEQuaternion &in) { out.x = in.x; out.y = in.y; out.z = in.z; out.w = in.w; }
static inline FEQuaternion ComposeKey(const FEQuaternion &a, const FEQuaternion &b) {
    FEQuaternion r;
    r.x = 0.0f;
    r.y = 0.0f;
    r.z = 0.0f;
    r.w = 1.0f;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    r.x += a.x * b.w + b.x * a.w;
    r.y += a.y * b.w + b.y * a.w;
    r.z += a.z * b.w + b.z * a.w;
    r.w = a.w * b.w - (a.x * b.x + a.y * b.y + a.z * b.z);
    return r;
}
static inline void Conjugate(FEQuaternion &q) { q.x = -q.x; q.y = -q.y; q.z = -q.z; }
void FEObject::SetupMoveToTracks() {
    unsigned long count = currentScript->trackCount;
    FEKeyTrack *tracks = currentScript->tracks;
    for (unsigned long i = 0; i < count; ++i) {
        FEKeyTrack *track = &tracks[i];
        track->flags &= 0x7f;
        if (track->unknown_2 == 3 || track->unknown_2 == 4) {
            FEKeyNode &from = track->baseKey;
            void *value = (unsigned long *)data + track->dataOffset;
            FEKeyNode *key = (FEKeyNode *)track->keys.GetHead();
            if (!key) continue;
            switch (track->unknown_0) {
            case 1: *(long *)&key->value = *(long *)value - *(long *)&from.value; break;
            case 2: *(float *)&key->value = *(float *)value - *(float *)&from.value; break;
            case 3: Assign(*(FEVector2 *)&key->value, Subtract(*(FEVector2 *)value, *(FEVector2 *)&from.value)); break;
            case 4: Assign(*(FEVector3 *)&key->value, *(FEVector3 *)value - *(FEVector3 *)&from.value); break;
            case 5: {
                FEQuaternion inverse = *(FEQuaternion *)&from.value;
                Conjugate(inverse);
                Assign(*(FEQuaternion *)&key->value, ComposeKey(*(FEQuaternion *)value, inverse));
                break;
            }
            case 6: {
                FEColor delta = *(FEColor *)value - *(FEColor *)&from.value;
                *(FEColor *)&key->value = delta;
                break;
            }
            }
        }
    }
}
