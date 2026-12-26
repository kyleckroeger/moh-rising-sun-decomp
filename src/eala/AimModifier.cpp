// AI-assisted reconstruction of source/Character/AimModifier.cpp; see docs/Animation.md.
#pragma implementation "AimModifier.h"
#include "profile.h"
#include <map>
#include <math.h>
#include <string.h>
#include "AimModifier.h"
#include "PlaybackMath.h"

namespace EALA {
namespace Character {
AimModifier::AimModifier(Client *c)
    : enabled(0), reset(0), active(0), firstJoint(-1), lastJoint(-1), targetJoint(-1), speed(0.0f),
      weight(0.0f), halfCos(0.0f), halfSin(0.0f), damping(0.9f), client(c) {}
void AimModifier::SetEnabled(bool value) {
    enabled = value;
    active = 0;
    if (!enabled) {
        reset = 1;
        weight = 1.0f;
    }
}

static inline void ShiftJointsRight(int *first, int *src, int *dst) {
    do {
        *--dst = *--src;
    } while (first != src);
}
static inline void InsertJoint(dwi::fast_vec<int> &path, int *where, const int &index) {
    int *last = path.end();
    if (where != last) {
        ShiftJointsRight(where, last, last + 1);
    }
    *where = index;
    path.count++;
}

void AimModifier::Init(const EAGLAnim::Skeleton *skeleton, float rate, float angle, int first, int last,
                       int tip) {
    speed = rate;
    limit = angle;
    halfCos = cosf(angle * 0.5f);
    halfSin = sinf(angle * 0.5f);
    firstJoint = first;
    lastJoint = last;
    targetJoint = tip;
    const EAGLAnim::BoneData *bones = skeleton->GetBoneData();
    int bone = targetJoint;
    path.UseBuffer(pathStorage, 24);
    int *start = path.end();
    while (bone >= 0) {
        InsertJoint(path, start, bone);
        bone = bones[bone].mParentIdx;
    }

    dwi::fast_vec<int> indices;
    int storage[24];
    indices.UseBuffer(storage, 24);
    bone = lastJoint;
    while (bone != firstJoint) {
        indices.push_back(bone);
        bone = bones[bone].mParentIdx;
    }
    indices.push_back(firstJoint);
    joints.clear();
    joints.UseBuffer(jointStorage, 8);
    for (int i = 0; i < indices.size(); i++) {
        COORD4 rotation;
        rotation.x = rotation.y = rotation.z = 0.0f;
        rotation.w = 1.0f;
        Joint item;
        item.index = indices[i];
        item.rotation = rotation;
        joints.push_back(item);
    }
}

// Slots +8 and +16 appear in both soldier AimClient and LookAtClient tables.
class AimModifier::Client {
  public:
    virtual void GetTMLocalToWorld(EAGL::Transform &) const;
    virtual void GetTarget(COORD3 &) const;
};

static inline float Dot(const COORD3 &a, const COORD3 &b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline float Dot(const COORD4 &a, const COORD4 &b) {
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

static inline void Normalize(COORD3 &v) {
    float scale = 1.0f / sqrtf(Dot(v, v));
    v.x = scale * v.x;
    v.y = scale * v.y;
    v.z = scale * v.z;
}

static inline void Normalize(COORD4 &v) {
    float scale = 1.0f / sqrtf(Dot(v, v));
    v.x = scale * v.x;
    v.y = scale * v.y;
    v.z = scale * v.z;
    v.w = scale * v.w;
}

// Blending multiplies each component by the scale on the right. Products use the opposite order.
static inline void NormalizeBlend(COORD4 &v) {
    float scale = 1.0f / sqrtf(Dot(v, v));
    v.x *= scale;
    v.y *= scale;
    v.z *= scale;
    v.w *= scale;
}

static inline void Blend(COORD4 &out, const COORD4 &a, const COORD4 &b, float t) {
    if (!(Dot(a, b) <= 0.0f)) {
        out.x = a.x + t * (b.x - a.x);
        out.y = a.y + t * (b.y - a.y);
        out.z = a.z + t * (b.z - a.z);
        out.w = a.w + t * (b.w - a.w);
    } else {
        out.x = a.x - t * (b.x + a.x);
        out.y = a.y - t * (b.y + a.y);
        out.z = a.z - t * (b.z + a.z);
        out.w = a.w - t * (b.w + a.w);
    }
    NormalizeBlend(out);
}

static inline void Cross(COORD3 &out, const COORD3 &a, const COORD3 &b) {
    out.x = a.y * b.z - a.z * b.y;
    out.y = a.z * b.x - a.x * b.z;
    out.z = a.x * b.y - a.y * b.x;
}

static inline const float &Greater(const float &a, const float &b) {
    if (!(a >= b)) {
        return b;
    }
    return a;
}

static inline void RotateInPlace(COORD3 &v, const COORD4 &q) {
    COORD3 rotated;
    Rotate(rotated, v, q);
    memcpy(&v, &rotated, sizeof(v));
}

void AimModifier::ModifyPose(float step, float *pose) {
    COORD4 identity;
    identity.x = identity.y = identity.z = 0.0f;
    identity.w = 1.0f;

    // Each bone has a scale, rotation and position, each occupying four floats.
    COORD4 *rotations = (COORD4 *)(pose + 4);
    COORD4 *positions = (COORD4 *)(pose + 8);

    if (enabled) {
        // The active path only reapplies the saved corrections.
        if (!active) {
            float fade = 1.0f - step * speed / limit;
            if (!(fade >= 0.0f)) {
                fade = 0.0f;
            }
            for (int i = 0; i < joints.size(); ++i) {
                COORD4 previous = joints[i].rotation;
                COORD4 result;
                Blend(result, identity, previous, fade);
                // Both normalization steps are present in the original.
                Normalize(result);
                joints[i].rotation = result;
            }
        }
        for (int i = 0; i < joints.size(); ++i) {
            COORD4 adjustment = joints[i].rotation;
            int joint = joints[i].index;
            COORD4 *q = &rotations[joint * 3];
            COORD4 previous = *q;
            Product(*q, previous, adjustment);
            Normalize(*q);
        }
        if (active) {
            return;
        }

        float minCos = cosf(speed * step);
        COORD3 target;
        COORD3 forward = {0.0f, 1.0f, 0.0f};
        COORD3 world;
        EAGL::Transform transform;
        client->GetTarget(world);
        client->GetTMLocalToWorld(transform);
        transform.OrthoInverse();
        transform.TransformPoint(world, target);

        // Follow the two parts of the chain from opposite ends into the same joint space.
        for (int i = 0; i < path.size(); ++i) {
            int bone = path[i];
            EAGL::Transform local;
            const COORD4 &q = rotations[bone * 3];
            const COORD4 &p = positions[bone * 3];
            local.BuildQT(q.x, q.y, q.z, q.w, p.x, p.y, p.z);
            local.OrthoInverse();
            local.TransformPoint(target, target);
            if (bone == lastJoint) {
                break;
            }
        }
        Normalize(target);
        for (int i = path.size(); i > 0 && path[i - 1] != lastJoint; --i) {
            COORD4 *q = &rotations[path[i - 1] * 3];
            RotateInPlace(forward, *q);
        }
        Normalize(forward);

        float amount = 1.0f;
        float scale = 1.0f / (1.0f - halfCos);
        for (int i = 0; i < joints.size(); ++i) {
            float d = Dot(target, forward);
            if (!(d >= minCos)) {
                d = minCos;
            }
            if (!(d <= 1.0f)) {
                d = 1.0f;
            }
            COORD3 axis;
            Cross(axis, forward, target);
            Normalize(axis);
            // The quaternion uses half the angle between the two vectors.
            float cosine = sqrtf((d + 1.0f) * 0.5f);
            float sine = sqrtf(1.0f - cosine * cosine);
            axis.x = sine * axis.x;
            axis.y = sine * axis.y;
            axis.z = sine * axis.z;
            COORD4 delta;
            delta.x = axis.x;
            delta.y = axis.y;
            delta.z = axis.z;
            delta.w = cosine;
            Normalize(delta);
            COORD4 adjustment;
            Blend(adjustment, identity, delta, amount);
            Normalize(adjustment);

            COORD4 accumulated;
            COORD4 saved = joints[i].rotation;
            Product(accumulated, saved, adjustment);
            Normalize(accumulated);
            amount = Greater(amount * 0.5f, amount * (1.0f - accumulated.w) * scale);
            if (!(amount <= 1.0f)) {
                amount = 1.0f;
            }
            if (!(amount >= 0.0f)) {
                amount = 0.0f;
            }
            joints[i].rotation = accumulated;

            int joint = joints[i].index;
            COORD4 *q = &rotations[joint * 3];
            COORD4 previous = *q;
            RotateInPlace(target, *q);
            Product(*q, previous, adjustment);
            Normalize(*q);
            RotateInPlace(forward, *q);
        }
    } else if (reset) {
        for (int i = 0; i < joints.size(); ++i) {
            COORD4 saved = joints[i].rotation;
            COORD4 adjustment;
            COORD4 &q = rotations[joints[i].index * 3];
            COORD4 previous = q;
            Blend(adjustment, identity, saved, weight);
            Product(q, previous, adjustment);
            Normalize(q);
            joints[i].rotation = adjustment;
        }
        weight -= step * 4.0f;
        if (!(weight > 0.0f)) {
            weight = 0.0f;
            reset = 0;
            for (int i = 0; i < joints.size(); ++i) {
                joints[i].rotation = identity;
            }
        }
    }
}

AimModifier::~AimModifier() {}
} // namespace Character
} // namespace EALA
