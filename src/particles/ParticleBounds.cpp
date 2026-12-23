// Adapted from kyleckroeger and contributors' CC0 Frontline particlesystem.cpp.
// The class setup and lifetime functions were reconstructed from GR8E69.
// GR8E69 differences and target evidence in docs/research/particle-drawing.md.
#include "ParticleRecipe.h"
#include "ParticleClock.h"

#include "Screen.h"
#include "EAGLDraw.h"

void CParticleSystem::DeActivate() {
    flags.active = 0;
    deactivationTicks = CPSManager::GetCurrentTicks();
}
// Clear the unidentified top flag bit only for nondestroyable systems.
void CParticleSystem::Terminate() {
    if (!flags.destroyable)
        flags.unknown_31 = 0;
    MarkForDestruction(1);
}

static inline void Scale(CVector3 &out, const CVector3 &v, float t) {
    out.x = v.x * t;
    out.y = v.y * t;
    out.z = v.z * t;
}

static inline float MinF(float b, float a) { if (!(b <= a)) b = a; return b; }
static inline float MaxF(float b, float a) { if (!(b >= a)) b = a; return b; }
static inline void IncludeMin(CVector3 &low, const CVector3 &p) {
    low.x = MinF(p.x, low.x);
    low.y = MinF(p.y, low.y);
    low.z = MinF(p.z, low.z);
}
static inline void IncludeMax(CVector3 &high, const CVector3 &p) {
    high.x = MaxF(p.x, high.x);
    high.y = MaxF(p.y, high.y);
    high.z = MaxF(p.z, high.z);
}
// The stored acceleration is the quadratic coefficient, with no extra 1/2.
// Inferred: a component by its index. The original computes v0's third component from a pointer to v0.
static inline float Component(const CVector3 &v, int index) {
    return (&v.x)[index];
}

static inline void IncludeTurn(float a, float v, float limit, float &low, float &high) {
    float t = v * -0.5f / a;
    if (!(t <= 0.0f) && !(t >= limit)) {
        float p = v * t + a * t * t;
        if (!(p >= low))
            low = p;
        else if (!(p <= high))
            high = p;
    }
}

static inline void Sum(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
}

static inline void Sub(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline void Lerp(CVector3 &out, const CVector3 &low, const CVector3 &high, float t) {
    Sub(out, high, low);
    out *= t;
    out += low;
}

void CParticleSystem::UpdateBoundingBox() {
    const float epsilon = 0.00001f;
    if (!flags.unknown_29) {
        vector40 = CVector3(3.4028235e38f, 3.4028235e38f, 3.4028235e38f);
        vector50 = CVector3(-3.4028235e38f, -3.4028235e38f, -3.4028235e38f);

        CVector3 v0, v1, a;
        float life = GetParticleLifetime();
        GetParticleVelocity(v0, v1);
        GetParticleAcceleration(a);
        CVector3 p0, p1, at;
        Scale(at, a, life * life);
        Scale(p0, v0, life);
        Scale(p1, v1, life);
        p0 += at;
        p1 += at;
        IncludeMin(vector40, p0);
        IncludeMax(vector50, p1);

        CVector3 lo(0, 0, 0), hi(0, 0, 0);
        if (!(__builtin_fabsf(a.x) <= epsilon)) {
            IncludeTurn(a.x, Component(v0, 0), life, lo.x, hi.x);
            IncludeTurn(a.x, Component(v1, 0), life, lo.x, hi.x);
        }
        if (!(__builtin_fabsf(a.y) <= epsilon)) {
            IncludeTurn(a.y, Component(v0, 1), life, lo.y, hi.y);
            IncludeTurn(a.y, Component(v1, 1), life, lo.y, hi.y);
        }
        if (!(__builtin_fabsf(a.z) <= epsilon)) {
            IncludeTurn(a.z, Component(v0, 2), life, lo.z, hi.z);
            IncludeTurn(a.z, Component(v1, 2), life, lo.z, hi.z);
        }
        IncludeMin(vector40, lo);
        IncludeMax(vector50, hi);

        CVector3 minPos, maxPos;
        GetParticlePosition(minPos, maxPos);
        vector40 += minPos;
        vector50 += maxPos;
        CVector3 minSize, maxSize;
        float scale;
        GetParticleSize(minSize, maxSize, scale);
        float radius;
        if (!(maxSize.x <= maxSize.y))
            radius = maxSize.x * 0.5f;
        else
            radius = maxSize.y * 0.5f;
        if (!(scale <= 1.0f))
            radius *= scale;
        {
            CVector3 margin(radius, radius, radius);
            vector40 -= margin;
            vector50 += margin;
        }
        vector60 = vector40;
        vector70 = vector50;
        Lerp(vector80, vector40, vector50, 0.5f);
        flags.unknown_29 = 1;
    }

    if (IsMoving()) {
        CVector3 sv, sa, at;
        GetSystemInitialVelocity(sv);
        GetSystemAcceleration(sa);
        float t = (unknown_154 - startTicks) / CScreen::m_sTickPerSecond;
        float age = (CPSManager::GetCurrentTicks() - unknown_154) / CScreen::m_sTickPerSecond;
        CVector3 start, velocity, end;
        Scale(at, sa, t * t);
        Scale(start, sv, t);
        start += at;
        CVector3 lo = start, hi = start;
        Scale(velocity, sa, t + t);
        velocity += sv;
        Scale(end, velocity, age);
        end += start;
        Scale(at, sa, age * age);
        end += at;
        IncludeMin(lo, end);
        IncludeMax(hi, end);
        CVector3 lowTurn = lo, highTurn = hi;
        if (!(__builtin_fabsf(sa.x) <= epsilon))
            IncludeTurn(sa.x, velocity.x, age, lowTurn.x, highTurn.x);
        if (!(__builtin_fabsf(sa.y) <= epsilon))
            IncludeTurn(sa.y, velocity.y, age, lowTurn.y, highTurn.y);
        if (!(__builtin_fabsf(sa.z) <= epsilon))
            IncludeTurn(sa.z, velocity.z, age, lowTurn.z, highTurn.z);
        IncludeMin(lo, lowTurn);
        IncludeMax(hi, highTurn);
        Sum(vector40, lo, vector60);
        Sum(vector50, hi, vector70);
        Lerp(vector80, vector40, vector50, 0.5f);
    }
}
