// AI-assisted reconstruction from GR8E69. See docs/ParticleRecipes.md.
#include "profile.h"
#include "MeshParticle.h"
#include "StaticMesh.h"
extern "C" float sqrtf(float);

static inline void Scale(CVector3 &out, const CVector3 &v, float k) {
    out.x = v.x * k;
    out.y = v.y * k;
    out.z = v.z * k;
}

static inline void Scale(MeshParticleColor &out, const MeshParticleColor &v, float k) {
    out.r = v.r * k;
    out.g = v.g * k;
    out.b = v.b * k;
    out.a = v.a * k;
}

static inline void MeshBounds(const StaticMesh *mesh, float *center, float &radius) {
    if (mesh->part0) {
        StaticMeshPart *part = mesh->part0;
        center[0] = part->center[0];
        center[1] = part->center[1];
        center[2] = part->center[2];
        radius = part->radius;
    } else if (mesh->part1) {
        StaticMeshPart *part = mesh->part1;
        center[0] = part->center[0];
        center[1] = part->center[1];
        center[2] = part->center[2];
        radius = part->radius;
    }
}

static inline void Max(float &a, const float &b) { if (!(b <= a)) a = b; }
static inline void Min(float &a, const float &b) { if (!(b >= a)) a = b; }

void MeshParticleSystem::UpdateParticles(float dt) {
    CVector3 acceleration, previous;
    MeshParticleColor oldColor;
    CVector3 low, high;
    acceleration.Set(definition->contents->entries[22]->value.scalar,
                     definition->contents->entries[23]->value.scalar,
                     definition->contents->entries[24]->value.scalar);
    acceleration *= dt;
    float drag = 1.0f - definition->contents->entries[25]->value.scalar;
    low = localToWorld.GetPos();
    high = localToWorld.GetPos();
    MeshParticleIterator it;
    it = Particles().begin();
    while (it != Particles().end()) {
        MeshParticleIterator next = it;
        ++next;
        MeshParticle &p = *it;
        p.life += p.lifeRate * dt;
        previous = p.position;
        Scale(p.position, p.velocity, dt);
        p.position += previous;
        p.velocity *= drag;
        p.velocity += acceleration;
        previous = p.angles;
        Scale(p.angles, p.angularVelocity, dt);
        p.angles += previous;
        p.scale += p.scaleRate * dt;
        // The original copies the old color but stores only the scaled rate.
        oldColor = p.color;
        Scale(p.color, p.colorRate, dt);
        if (!(p.life > 0.0f)) {
            ReleaseParticle(Particles(), it);
        } else {
            Max(high.x, p.position.x);
            Max(high.y, p.position.y);
            Max(high.z, p.position.z);
            Min(low.x, p.position.x);
            Min(low.y, p.position.y);
            Min(low.z, p.position.z);
        }
        it = next;
    }
    CVector3 half;
    half.x = (high.x - low.x) * 0.5f;
    half.y = (high.y - low.y) * 0.5f;
    half.z = (high.z - low.z) * 0.5f;
    CVector3 midpoint(low.x + half.x, low.y + half.y, low.z + half.z);
    float size = sqrtf(half.LengthSquared());
    float scale = definition->contents->entries[38]->value.scalar + definition->contents->entries[39]->value.scalar;
    float meshCenter[3], meshRadius = 0.0f;
    MeshBounds(definition->mesh->mesh, meshCenter, meshRadius);
    size += meshRadius * scale * 1.2f;
    if (!(size >= 1.0f))
        size = 1.0f;
    *(CVector3 *)center = midpoint;
    radius = size;
}
