// AI-assisted reconstruction from GR8E69. See docs/Bullets.md.
#include "Thrown.h"
extern "C" float sqrtf(float);

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float d = a.x * b.x;
    d += a.y * b.y;
    d += a.z * b.z;
    return d;
}

static inline void Scale(CVector3 &out, const CVector3 &v, float t) {
    out.x = v.x * t;
    out.y = v.y * t;
    out.z = v.z * t;
}

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

int CThrownObject::Constrain(float dt) {
    if (!(bits.touched2 && dt >= 1.0f)) return 1;

    float length = sqrtf(field_320.LengthSquared());
    if (length != 0.0f) field_320 *= 1.0f / length;
    CVector3 reflected(field_320);
    float projection = Dot(velocity, reflected);
    if (!(projection < 0.0f)) {
        bits.touched2 = 0;
        return 1;
    }
    reflected *= 2.0f * projection;
    velocity -= reflected;
    CVector3 normal, tangent;
    projection = Dot(field_320, velocity);
    Scale(normal, field_320, projection);
    Subtract(tangent, velocity, normal);
    if (!impactSound || bits.touched)
        normal *= definition->data->restitution->value;
    if (!(Dot(normal, normal) >= 0.0001f))
        normal.Zero();
    if (bits.touched) {
        tangent *= 1.0f - definition->data->friction->value;
    } else if (!impactSound) {
        float scale = 1.0f - definition->data->friction->value;
        scale *= scale;
        scale *= scale;
        scale *= scale;
        tangent *= scale;
    }
    normal += tangent;
    velocity = normal;
    return 1;
}
