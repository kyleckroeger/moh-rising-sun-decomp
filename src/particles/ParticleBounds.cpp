// Adapted from kyleckroeger and contributors' CC0 Frontline particlesystem.cpp.
// The class setup and lifetime functions were reconstructed from GR8E69.
// GR8E69 differences and target evidence in docs/research/particle-drawing.md.
#include "ParticleRecipe.h"
#include "ParticleClock.h"

#ifdef DECOMP_COMPARE
#include "Screen.h"
#include "EAGLDraw.h"

extern "C" void *DWI_alloc(const char *, int, int);
extern int g_bReady;
extern CScreen *g_pScreen;
extern CScene *g_pScene;
extern float g_WidthScale, g_HeightScale;
extern EAGL::DrawTextured eagl_draw_tex;

// The original pool's allocation is tagged with this line of its header.
static inline void InitPool(ParticleSystemList &list, int capacity) {
    list.capacity = capacity;
    list.storage = (ParticlePoolNode *)DWI_alloc("source/system/freepool.h:38", capacity * sizeof(ParticlePoolNode), 1024);
    list.active = 0;
    list.free = list.storage;
    list.count = 0;
    if (list.capacity > 0) {
        list.storage[list.capacity - 1].next = 0;
        for (int i = 0; i < list.capacity - 1; i++)
            list.free[i].next = &list.free[i + 1];
    }
}
void CParticleSystem::InitClass(CScreen *screen, CScene *scene) {
    g_pScreen = screen;
    g_pScene = scene;
    g_bReady = 1;
    g_WidthScale = (int)CScreen::m_sWidth * 0.5f;
    g_HeightScale = CScreen::m_sHeight * 0.5f;
    InitPool(g_particleSystemList, 128);
    eagl_draw_tex.Init();
}

#endif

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

#ifdef DECOMP_COMPARE
static inline void Scale(CVector3 &out, const CVector3 &v, float t) {
    out.x = v.x * t;
    out.y = v.y * t;
    out.z = v.z * t;
}

static inline void IncludeMin(CVector3 &low, const CVector3 &p) {
    low.x = !(p.x <= low.x) ? low.x : p.x;
    low.y = !(p.y <= low.y) ? low.y : p.y;
    low.z = !(p.z <= low.z) ? low.z : p.z;
}

static inline void IncludeMax(CVector3 &high, const CVector3 &p) {
    high.x = !(p.x >= high.x) ? high.x : p.x;
    high.y = !(p.y >= high.y) ? high.y : p.y;
    high.z = !(p.z >= high.z) ? high.z : p.z;
}

// The stored acceleration is the quadratic coefficient, with no extra 1/2.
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

static inline void Center(CVector3 &out, const CVector3 &low, const CVector3 &high) {
    out.x = high.x - low.x;
    out.y = high.y - low.y;
    out.z = high.z - low.z;
    out *= 0.5f;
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
            IncludeTurn(a.x, v0.x, life, lo.x, hi.x);
            IncludeTurn(a.x, v1.x, life, lo.x, hi.x);
        }
        if (!(__builtin_fabsf(a.y) <= epsilon)) {
            IncludeTurn(a.y, v0.y, life, lo.y, hi.y);
            IncludeTurn(a.y, v1.y, life, lo.y, hi.y);
        }
        if (!(__builtin_fabsf(a.z) <= epsilon)) {
            IncludeTurn(a.z, v0.z, life, lo.z, hi.z);
            IncludeTurn(a.z, v1.z, life, lo.z, hi.z);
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
        Center(vector80, vector40, vector50);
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
        Scale(velocity, sa, t + t);
        velocity += sv;

        CVector3 lo = start, hi = start;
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
        vector40.Set(lo.x + vector60.x, lo.y + vector60.y, lo.z + vector60.z);
        vector50.Set(hi.x + vector70.x, hi.y + vector70.y, hi.z + vector70.z);
        Center(vector80, vector40, vector50);
    }
}
#endif
