// AI-assisted reconstruction from GR8E69; see docs/research/feng-animation-lists.md.
// AI-assisted GR8E69 reconstruction. See docs/research/feng-animation-lists.md.
#include "FEngInterpolation.h"
#include <string.h>
#include <math.h>

void FEInterpLinear(FEScript *script, unsigned char index, long time, void *out) {
    FEKeyTrack *track = &script->tracks[index];
    FEInterpLinear(track, time, (long *)out + track->dataOffset);
}


struct FEKeyTriple { long data[3]; };
struct FEKeyQuad { long data[4]; };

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

void FEInterpLinear(FEKeyTrack *track, long time, void *out) {
    FEKeyNode *baseKey = &track->baseKey;
    FEKeyValue *base = &baseKey->value;
    float t = 0.0f;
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
    } else if (t == 0.0f || t == 1.0f) {
        // With flag 2 and a nonempty lookup the original addresses +0x10
        // through a null left endpoint. See the trace in the research note.
        FEKeyValue *delta = t == 0.0f ? &left->value : &right->value;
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

void FELerpInteger(long a, long b, float t, long *base, long *out) {
    *out = *base + a + (long)((b - a) * t + 0.5f);
}

void FELerpFloat(float a, float b, float t, float *base, float *out) {
    *out = *base + a + (b - a) * t;
}

void FELerpVector2(FEVector2 &a, FEVector2 &b, float t, FEVector2 *base, FEVector2 *out) {
    out->x = base->x + a.x + (b.x - a.x) * t;
    out->y = base->y + a.y + (b.y - a.y) * t;
}

void FELerpVector3(FEVector3 &a, FEVector3 &b, float t, FEVector3 *base, FEVector3 *out) {
    out->x = base->x + a.x + (b.x - a.x) * t;
    out->y = base->y + a.y + (b.y - a.y) * t;
    out->z = base->z + a.z + (b.z - a.z) * t;
}

// AI-assisted reconstruction from GR8E69; see docs/research/feng-animation-lists.md.

// Inferred inline helpers.
static inline FEQuaternion FEQuatScale(const FEQuaternion &a, float scale) {
    FEQuaternion r;
    r.x = a.x * scale;
    r.y = a.y * scale;
    r.z = a.z * scale;
    r.w = a.w * scale;
    return r;
}
static inline FEQuaternion FEQuatAdd(const FEQuaternion &a, const FEQuaternion &b) {
    FEQuaternion r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
}
static inline FEQuaternion FEQuatSubtract(const FEQuaternion &a, const FEQuaternion &b) {
    FEQuaternion r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
}
static inline FEQuaternion FEQuatMultiply(const FEQuaternion &a, const FEQuaternion &b) {
    FEQuaternion r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    r.x += a.x * b.w + b.x * a.w;
    r.y += a.y * b.w + b.y * a.w;
    r.z += a.z * b.w + b.z * a.w;
    r.w = a.w * b.w - (a.x * b.x + a.y * b.y + a.z * b.z);
    return r;
}
static inline float FEQuatDot(const FEQuaternion &a, const FEQuaternion &b) {
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}
static inline void FEQuatAssign(FEQuaternion &out, const FEQuaternion &in) {
    out.x = in.x;
    out.y = in.y;
    out.z = in.z;
    out.w = in.w;
}

void FELerpQuaternion(FEQuaternion &a, FEQuaternion &b, float t,
                      FEQuaternion *base, FEQuaternion *out) {
    FEQuaternion next = b;
    float dot = FEQuatDot(a, next);
    if (!(dot >= 0.0f)) {
        next.x = -next.x;
        next.y = -next.y;
        next.z = -next.z;
        next.w = -next.w;
        dot = -dot;
    }
    if (!(dot >= 0.999f)) {
        float angle = acosf(dot);
        float sine = sinf(angle);
        float right = sinf(angle * t);
        float left = sinf(angle * (1.0f - t));
        FEQuaternion value = FEQuatScale(FEQuatAdd(FEQuatScale(a, left), FEQuatScale(next, right)), 1.0f / sine);
        next.x = value.x;
        next.y = value.y;
        next.z = value.z;
        next.w = value.w;
    } else {
        // The target uses the original b here, even after negating next above.
        float one = 1.0f;
        FEQuaternion value = FEQuatAdd(a, FEQuatScale(FEQuatSubtract(b, a), t));
        float inverse = one / sqrtf(FEQuatDot(value, value));
        if (!(inverse <= 0.00001f)) {
            value.x *= inverse;
            value.y *= inverse;
            value.z *= inverse;
            value.w *= inverse;
        } else {
            value.x = value.y = value.z = 0.0f;
            value.w = one;
        }
        next.x = value.x;
        next.y = value.y;
        next.z = value.z;
        next.w = value.w;
    }
    FEQuatAssign(*out, FEQuatMultiply(next, *base));
}

void FELerpColor(FEColor &a, FEColor &b, float t, FEColor *base, FEColor *out) {
    out->b = base->b + a.b + (int)((b.b - a.b) * t + 0.5f);
    out->g = base->g + a.g + (int)((b.g - a.g) * t + 0.5f);
    out->r = base->r + a.r + (int)((b.r - a.r) * t + 0.5f);
    out->a = base->a + a.a + (int)((b.a - a.a) * t + 0.5f);
}
