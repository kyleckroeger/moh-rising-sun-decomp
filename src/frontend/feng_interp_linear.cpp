// AI-assisted GR8E69 reconstruction. See docs/research/feng-animation-lists.md.
#include "FEngInterpolation.h"

// The initial zero precedes the eight-byte aligned conversion pool.
static const float zero[] __attribute__((section(".rodata.zero"))) = {0.0f};

struct FEKeyTriple { long data[3]; };
struct FEKeyQuad { long data[4]; };

static inline FEQuaternion ComposeKey(const FEQuaternion &a, const FEQuaternion &b) {
    FEQuaternion r;
    r.x = zero[0];
    r.y = zero[0];
    r.z = zero[0];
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

void FEInterpLinear(FEKeyTrack *track, long time, void *out) {
    FEKeyNode *baseKey = &track->baseKey;
    FEKeyValue *base = &baseKey->value;
    float t = zero[0];
    FEKeyNode *right = 0;
    FEKeyNode *left = 0;
    if (track->keys.GetNumElements()) {
        switch (track->flags & 0x7f) {
        case 0:
            right = track->GetDeltaKeyAt(time);
            if (right) {
                left = (FEKeyNode *)right->prev;
                if (!left || time >= right->time)
                    t = 1.0f;
                else
                    t = (float)(time - left->time) / (right->time - left->time);
            }
            break;
        case 1:
            right = track->GetDeltaKeyAt(time);
            if (right) {
                if (right->time < time) {
                    left = right;
                    right = (FEKeyNode *)track->keys.GetHead();
                    t = (float)(time - left->time) / (track->lastKeyTime - left->time + right->time);
                } else if (right->time == time) {
                    left = right;
                } else {
                    left = (FEKeyNode *)right->prev;
                    if (!left) {
                        left = track->GetKeyAt(track->lastKeyTime);
                        t = (float)(time + track->lastKeyTime - left->time) /
                            (track->lastKeyTime - left->time + right->time);
                    } else {
                        t = (float)(time - left->time) / (right->time - left->time);
                    }
                }
            }
            break;
        case 2:
            // The reflected lookup does not set the left endpoint in GR8E69.
            if (time > track->lastKeyTime)
                time = 2 * track->lastKeyTime - time;
            right = track->GetDeltaKeyAt(time);
            break;
        }
    }

    if (!right) {
        FEKeyValue *value = &baseKey->value;
        switch (track->unknown_0) {
        case 1:
        case 2: *(long *)out = *(long *)value; break;
        case 3: {
            unsigned long x = value->word[0], y = value->word[1];
            ((unsigned long *)out)[0] = x;
            ((unsigned long *)out)[1] = y;
            break;
        }
        case 4: *(FEKeyTriple *)out = *(FEKeyTriple *)value; break;
        case 5:
        case 6: *(FEKeyQuad *)out = *(FEKeyQuad *)value; break;
        }
    } else if (t == zero[0] || t == 1.0f) {
        // With flag 2 and a nonempty lookup the original addresses +0x10
        // through a null left endpoint. See the trace in the research note.
        FEKeyValue *delta = t == zero[0] ? &left->value : &right->value;
        switch (track->unknown_0) {
        case 1:
            *(long *)out = *(long *)base + *(long *)delta;
            break;
        case 2:
            *(float *)out = *(float *)base + *(float *)delta;
            break;
        case 3: {
            FEVector2 &a = *(FEVector2 *)base, &b = *(FEVector2 *)delta;
            ((FEVector2 *)out)->x = a.x + b.x;
            ((FEVector2 *)out)->y = a.y + b.y;
            break;
        }
        case 4: {
            FEVector3 &a = *(FEVector3 *)base, &b = *(FEVector3 *)delta;
            ((FEVector3 *)out)->x = a.x + b.x;
            ((FEVector3 *)out)->y = a.y + b.y;
            ((FEVector3 *)out)->z = a.z + b.z;
            break;
        }
        case 5: {
            const FEQuaternion &q = ComposeKey(*(FEQuaternion *)delta, *(FEQuaternion *)base);
            FEQuaternion &result = *(FEQuaternion *)out;
            result.x = q.x;
            result.y = q.y;
            result.z = q.z;
            result.w = q.w;
            break;
        }
        case 6: {
            FEColor &a = *(FEColor *)base, &b = *(FEColor *)delta, &result = *(FEColor *)out;
            result.r = a.r + b.r;
            result.g = a.g + b.g;
            result.b = a.b + b.b;
            result.a = a.a + b.a;
            break;
        }
        }
    } else {
        switch (track->unknown_0) {
        case 1:
            FELerpInteger(*(long *)&left->value, *(long *)&right->value, t,
                          (long *)base, (long *)out);
            break;
        case 2:
            FELerpFloat(*(float *)&left->value, *(float *)&right->value, t,
                        (float *)base, (float *)out);
            break;
        case 3:
            FELerpVector2(*(FEVector2 *)&left->value, *(FEVector2 *)&right->value, t,
                          (FEVector2 *)base, (FEVector2 *)out);
            break;
        case 4:
            FELerpVector3(*(FEVector3 *)&left->value, *(FEVector3 *)&right->value, t,
                          (FEVector3 *)base, (FEVector3 *)out);
            break;
        case 5:
            FELerpQuaternion(*(FEQuaternion *)&left->value, *(FEQuaternion *)&right->value, t,
                             (FEQuaternion *)base, (FEQuaternion *)out);
            break;
        case 6:
            FELerpColor(*(FEColor *)&left->value, *(FEColor *)&right->value, t,
                        (FEColor *)base, (FEColor *)out);
            break;
        }
    }
}
