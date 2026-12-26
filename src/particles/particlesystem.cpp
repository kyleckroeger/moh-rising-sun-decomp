// AI-assisted reconstruction of particlesystem.cpp from GR8E69; see docs/ParticleRecipes.md and
// docs/research/particle-drawing.md. The bounds are adapted from kyleckroeger and contributors' CC0 Frontline
// particlesystem.cpp.
#pragma implementation "ParticleSystem.h"
#include "profile.h"
#include <map>
#include <math.h>
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "DwiContainers.h"
#include "CRC.h"
#include "ParticleRecipe.h"
#include "ParticleClock.h"
#include "Screen.h"
#include "EAGLDraw.h"
#include "DrawContext.h"
#include "Camera.h"
#include "Color.h"
#include "CharacterSkeleton.h"
#include "EffectAttachment.h"
#include "BoxSetters.h"
#include "CollisionMath.h"
#include "MatrixProduct.h"

using namespace EAGL;
using namespace EAGLInternal;

extern "C" float sqrtf(float);
unsigned int MathFunRandomUI32Raw();
extern float g_frameDel;

struct ParticleInitData {
    unsigned char unknown_0[48];
    CVector3 vector30, vector40, vector50, vector60, vector70, vector80, vector90;
    unsigned char unknown_a0[112];
};
struct ComputationIndex {
    unsigned short index0, index1;
    ComputationIndex() : index0(0), index1(0) {}
};

// Inferred: the startup code makes sure that CMatrix is set up between the constructors of the two objects around this
// one, and there is room for a small object there, but no symbol. Hence the local label, which the assembler drops.
struct MatrixUser {
    MatrixUser() {
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
    }
};

unsigned int g_CurrentSeed = 0;
GeoPrimState *g_pStateObj = 0;
static int g_bReady = 0;
static CScreen *g_pScreen = 0;
static CScene *g_pScene = 0;
static CDrawContext *g_pContext = 0;
static float g_DefaultCameraHalfWidth = 0.700208f; // About the tangent of 35 degrees.
// 16 bytes without a symbol, which nothing uses. What they are is unknown; the assembler drops the local label.
static float g_unknown[4] __asm__(".Lg_unknown") __attribute__((aligned(16), unused)) = {1.0f, 1.0f, 0.0f, 0.0f};
static DrawTextured eagl_draw_tex;
ParticleSystemList g_particleSystemList;
DynamicModel g_EAGL_ParticleModelInit;
DynamicModel g_EAGL_ParticleModelDraw;
DynamicModel g_EAGL_ParticleModelDrawRot;
DynamicModel g_EAGL_ParticleModelDrawFog;
ParticleInitData g_PartSystemInitData;
ComputationIndex g_ComputationIndex;
static MatrixUser g_matrixUser __asm__(".Lg_matrixUser");
ParticleVertex CParticleSystem::m_PVerts[4] = {
    {CVector3(0.0f, 0.0f, 0.0f), 0.0f, 0.0f},
    {CVector3(0.0f, 0.0f, 0.0f), 1.0f, 0.0f},
    {CVector3(0.0f, 0.0f, 0.0f), 1.0f, 1.0f},
    {CVector3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
};
static int g_FogValue[4];
static float g_WidthScale, g_HeightScale;
static float g_fSizeScale;

// One linear-congruential step of the shared particle seed.
static inline void AdvanceSeed() { g_CurrentSeed = g_CurrentSeed * 1103515245 + 12345; }
// Each counted particle consumes eleven steps.
unsigned int IncrementSeed(unsigned int seed, int count) {
    g_CurrentSeed = seed;
    for (int i = 0; i < count; i++) {
        AdvanceSeed();
        AdvanceSeed();
        AdvanceSeed();
        AdvanceSeed();
        AdvanceSeed();
        AdvanceSeed();
        AdvanceSeed();
        AdvanceSeed();
        AdvanceSeed();
        AdvanceSeed();
        AdvanceSeed();
    }
    return g_CurrentSeed;
}

CParticleSystem::CParticleSystem() {
}

CParticleSystem::~CParticleSystem() {}

void *CParticleSystem::operator new(unsigned int, void *storage) { return storage; }
void CParticleSystem::operator delete(void *) {}

void CParticleSystem::ResetSystem() {
    g_particleSystemList.Reset();
}

void CParticleSystem::InitClass(CScreen *screen, CScene *scene) {
    g_pScreen = screen;
    g_pScene = scene;
    g_bReady = 1;
    g_WidthScale = (int)CScreen::m_sWidth * 0.5f;
    g_HeightScale = CScreen::m_sHeight * 0.5f;
    g_particleSystemList.Init(128);
    eagl_draw_tex.Init();
}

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

void CParticleSystem::SetupAlphaFade() {
    if (UseFade()) {
        float start, end;
        GetParticleFade(start, end);
        float scale = 1.0f / (end - 1.0f);
        fadeInScale = 1.0f / start;
        fadeOutScale = scale;
        fadeOutOffset = 1.0f - end * scale;
    } else {
        fadeInScale = 1.0f;
        fadeOutOffset = 0.0f;
        fadeOutScale = 1.0f;
    }
}

// The graphics FIFO, written as floats and as colour bytes.
// The type and the helper names in this file are inferred.
union ParticlePort {
    float real;
    unsigned char byte;
};
volatile ParticlePort particlePort __attribute__((address(0xcc008000)));

static inline void Position(float x, float y, float z) {
    particlePort.real = x;
    particlePort.real = y;
    particlePort.real = z;
}

static inline void Color(unsigned char r, unsigned char g, unsigned char b, unsigned char a) {
    particlePort.byte = r;
    particlePort.byte = g;
    particlePort.byte = b;
    particlePort.byte = a;
}

static inline void TexCoord(float s, float t) {
    particlePort.real = s;
    particlePort.real = t;
}

static inline void Difference(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline void TransformPoint(CVector3 &out, const CVector3 &v, const CMatrix &m) {
    CVector3 r;
    r.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x + m.row[3].x;
    r.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y + m.row[3].y;
    r.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z + m.row[3].z;
    out = r;
}

static inline void TransformDirection(CVector3 &out, const CVector3 &v, const CMatrix &m) {
    CVector3 r;
    r.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x;
    r.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y;
    r.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z;
    out = r;
}

static inline void ToLocal(CVector3 &out, const CVector3 &v, const CMatrix &m) {
    out.x = v.x * m.row[0].x + v.y * m.row[0].y + v.z * m.row[0].z;
    out.y = v.x * m.row[1].x + v.y * m.row[1].y + v.z * m.row[1].z;
    out.z = v.x * m.row[2].x + v.y * m.row[2].y + v.z * m.row[2].z;
}

struct ParticleTint {
    float r, g, b, a;
    void Set(float ar, float ag, float ab, float aa) {
        r = ar;
        g = ag;
        b = ab;
        a = aa;
    }
    void Subtract(const ParticleTint &end, const ParticleTint &start) {
        r = end.r - start.r;
        g = end.g - start.g;
        b = end.b - start.b;
        a = end.a - start.a;
    }
    void Scale(const ParticleTint &o, float t) {
        r = o.r * t;
        g = o.g * t;
        b = o.b * t;
        a = o.a * t;
    }
    void Add(const ParticleTint &o) {
        r += o.r;
        g += o.g;
        b += o.b;
        a += o.a;
    }
    void Interpolate(const ParticleTint &s, const ParticleTint &e, float t) {
        r = s.r + (e.r - s.r) * t;
        g = s.g + (e.g - s.g) * t;
        b = s.b + (e.b - s.b) * t;
        a = s.a + (e.a - s.a) * t;
    }
};

static inline float RandomFraction() {
    g_CurrentSeed = g_CurrentSeed * 1103515245 + 12345;
    return (float)(g_CurrentSeed & 0x7fffffff) * (1.0f / 2147483648.0f);
}

static inline void RandomVector(CVector3 &out, const CVector3 &range) {
    out.x = range.x * RandomFraction();
    out.y = range.y * RandomFraction();
    out.z = range.z * RandomFraction();
}

void CParticleSystem::Render(CDrawContext &context) {
    static int g_bThrottleParticles = 0;
    static float throttleThreshold = 3.0f;
    static float missedFramesAverage = 0.0f;
    CVector3 cameraRight, cameraUp, cameraForward;
    g_pStateObj = eagl_draw_tex.GetState();
    g_pStateObj->SetTransparencyMethod(TM_ALPHA);
    g_pStateObj->SetAlphaBlendMode(ABM_BLEND);
    g_pStateObj->SetDepthTestMethod(DTM_LEQUAL);
    g_pStateObj->extension.SetZWritesEnable(false);
    g_pStateObj->SetAlphaTestEnable(false);
    g_pStateObj->SetCullEnable(false);

    g_pContext = &context;
    g_pContext->camera->GetRightward(cameraRight);
    g_pContext->camera->GetUpward(cameraUp);
    g_pContext->camera->GetForward(cameraForward);
    const float widthScale = 0.2828f;
    g_fSizeScale = (g_DefaultCameraHalfWidth * 0.5f) / (context.camera->projectionX * widthScale);
    switch (GetRenderType()) {
    case 2: g_pStateObj->SetAlphaBlendMode(ABM_BLEND); break;
    case 0: g_pStateObj->SetAlphaBlendMode(ABM_ADD); break;
    case 1: g_pStateObj->SetAlphaBlendMode(ABM_SUBTRACT); break;
    }
    CMatrix model;
    GetLocalToWorld(model);
    CMatrix local;
    GetLocalToWorld(local);

    bool fogEnabled = false;
    CVector3 delta, center, eye;
    TransformPoint(center, vector80, local);
    context.camera->GetPosition(eye);
    Difference(delta, center, eye);
    distanceSquared = delta.LengthSquared();
    float fog = 0.0f;
    float fogScale = 1.0f;
    if (GetFogEnable() && g_pContext->GetFogValue(sqrtf(distanceSquared), fog))
        fogEnabled = true;
    if (fogEnabled) {
        fog = 1.0f - fog;
        g_FogValue[3] = (int)(fog * 255.0f) << 4;
        fogScale = fog * 5.0f;
        if (fogScale > 1.0f)
            fogScale = 1.0f;
    }
    bool oldFog;
    ContextExtension(Device::Get()->GetCurrentRenderContext())->GetFogEnable(oldFog);
    if (fogEnabled && !oldFog)
        ContextExtension(Device::Get()->GetCurrentRenderContext())->SetFogEnable(true);
    else if (!fogEnabled && oldFog)
        ContextExtension(Device::Get()->GetCurrentRenderContext())->SetFogEnable(false);

    float now = unknown_15c;
    int delay = GetEmmisionDelay();
    int rate = GetEmmisionRate();
    float life = GetParticleLifetime();
    float lifeTicks = life * CScreen::m_sTickPerSecond;
    float last = unknown_158;
    if (!flags.active && last > deactivationTicks)
        last = deactivationTicks;

    if (g_bThrottleParticles) {
        float missed = g_frameDel - (CScreen::m_sTickValue + CScreen::m_sTickValue);
        const float recovery = 3.0f;
        missedFramesAverage = missedFramesAverage * 0.9f + missed * 0.1f;
        if (missedFramesAverage >= throttleThreshold) {
            throttleThreshold = 0.0f;
            if (rate > 1 && missed > 1.0f) {
                rate /= (int)missed;
                if (rate < 1)
                    rate = 1;
            }
        } else {
            throttleThreshold = recovery;
        }
    }
    unsigned int startSeed = GetSeed();
    CVector3 size0, size1, sizeDelta, pos0, pos1, posDelta, vel0, vel1, velDelta;
    CVector3 systemVelocity, systemAcceleration, particleAccel;
    CColor c0, c1, c2, c3;
    float growth, rot0, rot1, alpha0, alpha1, alpha2, fadeIn, fadeOut;
    GetParticleSize(size0, size1, growth);
    GetParticlePosition(pos0, pos1);
    GetParticleVelocity(vel0, vel1);
    GetSystemInitialVelocity(systemVelocity);
    GetSystemAcceleration(systemAcceleration);
    GetParticleAcceleration(particleAccel);
    GetParticleColor(c0, c1, c2, c3);
    GetParticleRotation(rot0, rot1);
    GetParticleAlpha(alpha0, alpha1, alpha2);
    GetParticleFade(fadeIn, fadeOut);

    const float alphaScale = 255.0f / 128.0f;
    alpha0 *= alphaScale;
    alpha0 *= fogScale;
    alpha1 *= alphaScale;
    alpha1 *= fogScale;
    alpha2 *= alphaScale;
    alpha2 *= fogScale;
    size1 *= 2.5f;
    size0 *= 2.5f;
    size0.y *= 0.7f;
    size1.y *= 0.7f;
    Difference(sizeDelta, size1, size0);
    growth -= 1.0f;
    Difference(posDelta, pos1, pos0);
    Difference(velDelta, vel1, vel0);
    rot0 *= 3.14159265f;
    rot0 *= life + life;
    rot1 *= 3.14159265f;
    rot1 *= life + life;
    float rotDelta = rot1 - rot0;

    ParticleTint tint0, tint1, tint2, tint3, startDelta, endDelta;
    tint0.Set(c0.r, c0.g, c0.b, alpha0);
    tint1.Set(c1.r, c1.g, c1.b, alpha1);
    tint2.Set(c2.r, c2.g, c2.b, alpha2);
    tint3.Set(c3.r, c3.g, c3.b, alpha2);
    startDelta.Subtract(tint1, tint0);
    endDelta.Subtract(tint3, tint2);

    CVector3 right, up, forward;
    const float secondsPerTick = 1.0f / 60.0f;
    float elapsed = now - unknown_154;
    float ageSeconds = elapsed * secondsPerTick;
    float ageStep = -float(delay) * secondsPerTick;
    float age = elapsed / lifeTicks;
    float fractionStep = -float(delay) / lifeTicks;
    float birthSeconds = (unknown_154 - startTicks) * secondsPerTick;
    float birthStep = delay * secondsPerTick;
    ToLocal(right, cameraRight, localToWorld);
    ToLocal(up, cameraUp, localToWorld);
    ToLocal(forward, cameraForward, localToWorld);

    g_CurrentSeed = startSeed;
    gGlobalModelMatrix = *(const MATRIX4 *)&model;
    EAGL::Transform transform;
    transform.BuildMatrix(&gGlobalViewProjectionMatrix);
    transform.PrependMatrix(&gGlobalModelMatrix);
    gGlobalModelViewProjectionMatrix = *(MATRIX4 *)&transform;
    transform.BuildMatrix(&gGlobalViewMatrix);
    transform.PrependMatrix(&gGlobalModelMatrix);
    gGlobalModelViewMatrix = *(MATRIX4 *)&transform;
    transform = *(EAGL::Transform *)&gGlobalModelViewMatrix;
    EAGL::Transform::Transpose(transform, transform);
    GXLoadPosMtxImm(transform.m, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
    GXColor white = WhiteColour();
    GXSetChanAmbColor(GX_COLOR0A0, white);
    TevStage::SetPS2StyleOverBright(true, true);
    g_pStateObj->extension.Use();
    GeoPrimStateExtension::SetCurrentVertex(0x5200, 1);
    GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    TevStage::ResetToDefault();
    GXSetNumTevStages(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, 0, GX_PTIDENTITY);
    GXSetNumTexGens(1);
    definition->texture->Use();
    TevStage &stage = TevStages::gTevStages[0];
    stage.SetColourIn(GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    stage.SetAlphaIn(GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
    TevStage::SetHardware();

    for (int tick = (int)unknown_154; tick <= last; tick += delay) {
        CVector3 origin, drift, offset;
        Scale(offset, particleAccel, ageSeconds * ageSeconds);
        Scale(origin, systemVelocity, birthSeconds);
        Scale(drift, systemAcceleration, birthSeconds * birthSeconds);
        origin += drift;
        float halfSize = (1.0f + growth * age) * 0.5f;
        float fade;
        if (UseFade()) {
            if (age < fadeIn)
                fade = fadeInScale * age;
            else if (age > fadeOut)
                fade = fadeOutScale * age + fadeOutOffset;
            else
                fade = 1.0f;
        } else {
            fade = 1.0f;
        }

        GXBegin(GX_QUADS, GX_VTXFMT0, rate * 4);
        for (int i = 0; i < rate; ++i) {
            CVector3 pos, vel;
            ParticleTint tint;
            CVector3 size;
            {
                ParticleTint start, end;
                start.Scale(startDelta, RandomFraction());
                start.Add(tint0);
                end.Scale(endDelta, RandomFraction());
                end.Add(tint2);
                tint.Interpolate(start, end, age);
            }
            RandomVector(pos, posDelta);
            pos += pos0;
            RandomVector(vel, velDelta);
            vel += vel0;
            size.x = sizeDelta.x * RandomFraction();
            size.y = sizeDelta.y * RandomFraction();
            size += size0;
            tint.a *= fade;
            CVector3 center;
            center.x = (vel.x * ageSeconds + offset.x) + pos.x + origin.x;
            center.y = (vel.y * ageSeconds + offset.y) + pos.y + origin.y;
            center.z = (vel.z * ageSeconds + offset.z) + pos.z + origin.z;
            float angle = age * (rot0 + rotDelta * RandomFraction());
            CVector3 side, top;
            if (!IsRotating()) {
                Scale(side, right, halfSize * size.x);
                Scale(top, up, halfSize * size.y);
            } else {
                CMatrix rotation;
                rotation.BuildRot(forward, angle);
                TransformDirection(side, right, rotation);
                TransformDirection(top, up, rotation);
                side *= halfSize * size.x;
                top *= halfSize * size.y;
            }
            unsigned char red = (unsigned char)tint.r;
            unsigned char green = (unsigned char)tint.g;
            unsigned char blue = (unsigned char)tint.b;
            unsigned char alpha = (unsigned char)tint.a;
            CVector3 &v0 = m_PVerts[0].position;
            CVector3 &v1 = m_PVerts[1].position;
            CVector3 &v2 = m_PVerts[2].position;
            CVector3 &v3 = m_PVerts[3].position;
            v0.Set(center.x - side.x + top.x, center.y - side.y + top.y, center.z - side.z + top.z);
            v1.Set(center.x + side.x + top.x, center.y + side.y + top.y, center.z + side.z + top.z);
            v2.Set(center.x + side.x - top.x, center.y + side.y - top.y, center.z + side.z - top.z);
            v3.Set(center.x - side.x - top.x, center.y - side.y - top.y, center.z - side.z - top.z);
            Position(m_PVerts[0].position.x, m_PVerts[0].position.y, m_PVerts[0].position.z);
            Color(red, green, blue, alpha);
            TexCoord(m_PVerts[0].u, m_PVerts[0].v);
            Position(m_PVerts[1].position.x, m_PVerts[1].position.y, m_PVerts[1].position.z);
            Color(red, green, blue, alpha);
            TexCoord(m_PVerts[1].u, m_PVerts[1].v);
            Position(m_PVerts[2].position.x, m_PVerts[2].position.y, m_PVerts[2].position.z);
            Color(red, green, blue, alpha);
            TexCoord(m_PVerts[2].u, m_PVerts[2].v);
            Position(m_PVerts[3].position.x, m_PVerts[3].position.y, m_PVerts[3].position.z);
            Color(red, green, blue, alpha);
            TexCoord(m_PVerts[3].u, m_PVerts[3].v);
        }
        GXEnd();
        ageSeconds += ageStep;
        age += fractionStep;
        birthSeconds += birthStep;
    }
}

unsigned int CParticleSystem::GetSeed() const { return seed; }

void CParticleSystem::GetLocalToWorld(CMatrix &out) const { out = localToWorld; }

void CParticleSystem::GetSystemInitialVelocity(CVector3 &v) const { v = initialVelocity; }
void CParticleSystem::GetSystemAcceleration(CVector3 &v) const { v = acceleration; }

int CParticleSystem::GetRenderType() const { return definition->contents->data[30]->value; }
int CParticleSystem::GetEmmisionRate() const { return definition->contents->data[3]->value; }
int CParticleSystem::GetEmmisionDelay() const { return definition->contents->data[4]->value; }
float CParticleSystem::GetSystemLifetime() const { return definition->contents->data[5]->scalar; }
float CParticleSystem::GetParticleLifetime() const { return definition->contents->data[36]->scalar; }
void CParticleSystem::GetParticleRotation(float &a, float &b) const {
    a = definition->contents->data[37]->scalar;
    b = definition->contents->data[38]->scalar;
}

void CParticleSystem::GetParticleAlpha(float &a, float &b, float &c) const {
    a = definition->contents->data[25]->value;
    b = definition->contents->data[45]->value;
    c = definition->contents->data[29]->value;
}

void CParticleSystem::GetParticleFade(float &a, float &b) const {
    a = definition->contents->data[47]->scalar;
    b = definition->contents->data[48]->scalar;
}

// Scoped packing view, not a complete historical CColor definition.
union ColorPrefix {
    unsigned int word;
    struct {
        unsigned char r, g, b;
        // -1 supplies the observed all-ones alpha byte.
        signed char a;
    } rgba;
    ColorPrefix(unsigned char r, unsigned char g, unsigned char b) {
        rgba.r = r;
        rgba.g = g;
        rgba.b = b;
        rgba.a = -1;
    }
};
void CParticleSystem::GetParticleColor(CColor &a, CColor &b, CColor &c, CColor &d) const {
    *reinterpret_cast<unsigned int *>(&a) = ColorPrefix(definition->contents->data[22]->value,
                                                        definition->contents->data[23]->value,
                                                        definition->contents->data[24]->value)
                                                .word;
    *reinterpret_cast<unsigned int *>(&b) = ColorPrefix(definition->contents->data[39]->value,
                                                        definition->contents->data[40]->value,
                                                        definition->contents->data[41]->value)
                                                .word;
    *reinterpret_cast<unsigned int *>(&c) = ColorPrefix(definition->contents->data[26]->value,
                                                        definition->contents->data[27]->value,
                                                        definition->contents->data[28]->value)
                                                .word;
    *reinterpret_cast<unsigned int *>(&d) = ColorPrefix(definition->contents->data[42]->value,
                                                        definition->contents->data[43]->value,
                                                        definition->contents->data[44]->value)
                                                .word;
}

void CParticleSystem::GetParticleSize(CVector3 &a, CVector3 &b, float &extra) const {
    SetVectorPrefix(a, definition->contents->data[31]->scalar,
                    definition->contents->data[33]->scalar, 0.0f);
    SetVectorPrefix(b, definition->contents->data[32]->scalar,
                    definition->contents->data[34]->scalar, 0.0f);
    extra = definition->contents->data[35]->scalar;
}

void CParticleSystem::GetParticlePosition(CVector3 &a, CVector3 &b) const {
    SetVectorPrefix(a, definition->contents->data[7]->scalar,
                    definition->contents->data[8]->scalar,
                    definition->contents->data[9]->scalar);
    SetVectorPrefix(b, definition->contents->data[10]->scalar,
                    definition->contents->data[11]->scalar,
                    definition->contents->data[12]->scalar);
}

void CParticleSystem::GetParticleVelocity(CVector3 &a, CVector3 &b) const {
    SetVectorPrefix(a, definition->contents->data[13]->scalar,
                    definition->contents->data[14]->scalar,
                    definition->contents->data[15]->scalar);
    SetVectorPrefix(b, definition->contents->data[16]->scalar,
                    definition->contents->data[17]->scalar,
                    definition->contents->data[18]->scalar);
}

void CParticleSystem::GetParticleAcceleration(CVector3 &v) const { v = particleAcceleration; }

// Stand-in for a function that the original linker dropped: a 1.0f and a 0.0f are left between the constants of
// GetParticleAcceleration and SetSystemInitialVelocity. What it did is unknown.
CVector3 CParticleSystem::RemovedFunction() const {
    CVector3 v;
    v.Zero();
    return v;
}

// Normalize the no-fog field, then invert the resulting integer flag.
int CParticleSystem::GetFogEnable() const {
    int disabled;
    if (definition->contents->data[46]->value == 0)
        disabled = 0;
    else
        disabled = 1;
    return disabled ^ 1;
}

void CParticleSystem::SetSeed(unsigned int x) { seed = x; }

void CParticleSystem::SetParticleLifetime(float x) { definition->SetPartLifetime(x); }

void CParticleSystem::SetLocalToWorld(const CMatrix &matrix) { SetTMLocalToWorld(matrix); }

// Clear flag bit 29, then mark the system moving when either the initial velocity
// or the acceleration has a squared length of at least 1e-6. The two comparison
// spellings reproduce the original branch forms.
void CParticleSystem::SetSystemInitialVelocity(const CVector3 &v) {
    initialVelocity = v;
    flags.unknown_29 = 0;
    flags.moving = fabsf(initialVelocity.Dot(initialVelocity)) >= 1e-6f ||
                   !(fabsf(acceleration.Dot(acceleration)) < 1e-6f);
}

// Stand-in: the linker dropped this function, but its two constants are still there, the same as those of
// SetSystemInitialVelocity. Frontline has it, with the body of its neighbour.
void CParticleSystem::SetSystemAcceleration(const CVector3 &v) {
    acceleration = v;
    flags.unknown_29 = 0;
    flags.moving = fabsf(initialVelocity.Dot(initialVelocity)) >= 1e-6f ||
                   !(fabsf(acceleration.Dot(acceleration)) < 1e-6f);
}

void CParticleSystem::ExecuteDraw(CDrawContext &context, void **parameters) {
    ((CParticleSystem *)parameters[0])->Render(context);
}

// Positive priorities may take any free system; zero requires more than nine
// unused slots; negative priorities never allocate.
CParticleSystem *CParticleSystem::AllocSystem(int priority) {
    CParticleSystem *system = 0;
    int available = g_particleSystemList.capacity - g_particleSystemList.count;
    if (priority > 0 && available >= 0) {
        if (g_particleSystemList.free)
            system = g_particleSystemList.Pop();
    } else if (priority >= 0 && available > 9) {
        if (!g_particleSystemList.free)
            system = 0;
        else
            system = g_particleSystemList.Pop();
    }
    return system;
}
void CParticleSystem::ReleaseSystem(CParticleSystem *system) {
    g_particleSystemList.Free(system);
}

CParticleSystem *CParticleSystem::Create(CParticleDef *def) {
    int priority = def->AsProcDef()->contents->data[1]->value;
    CParticleSystem *system = AllocSystem(priority);
    if (system) {
        system = new (system) CParticleSystem;
        system->Init(def);
    }
    return system;
}

void CParticleSystem::MarkForDestruction(int countdown) {
    if (flags.destroyable) {
        ISubject::MarkForDestruction(countdown);
        g_scene.Remove(*this);
    }
}
void CParticleSystem::Destroy() {
    if (flags.destroyable) {
        ReleaseSystem(this);
        delete this;
    }
}

void CParticleSystem::HandleEvent(ISubject *subject, ESubjectEvent event) {
    switch ((int)event) {
    case 1:
    case 2: {
        CMatrix m;
        ((ISceneNode *)subject)->GetTMLocalToWorld(m);
        SetTMLocalToWorld(m);
        break;
    }
    case 4:
    case 8:
        Detach();
        MarkForDestruction(3);
        break;
    }
}

static inline void PostMultiply(CMatrix &m, const CMatrix &o) {
    CMatrix::s_TempMat = m;
    m.Multiply(o, CMatrix::s_TempMat);
}
void CParticleSystem::BeginUpdate(float dt) {
    unknown_15c += dt;
    if (flags.unknown_31) {
        if (subject) {
            CMatrix m;
            ((ISceneNode *)subject)->GetTMLocalToWorld(m);
            if (attachMatrix)
                PostMultiply(m, *attachMatrix);
            PostMultiply(m, matrix100);
            SetTMLocalToWorld(m);
        }
        // Advance the seed for each emission that left the lifetime window.
        float lifetime = GetParticleLifetime() * CScreen::m_sTickPerSecond;
        unknown_158 += dt;
        float start = unknown_154;
        if (!(unknown_158 - start <= lifetime)) {
            int delay = GetEmmisionDelay();
            unknown_154 += delay * ((int)dt / delay + 1);
            int count = (int)(unknown_154 - start) / delay;
            unsigned int oldSeed = GetSeed();
            SetSeed(IncrementSeed(oldSeed, count * GetEmmisionRate()));
        }
        if (flags.active) {
            float life = GetSystemLifetime();
            if (life != 0.0f) {
                float end = startTicks + life * CScreen::m_sTickPerSecond;
                if (!(CPSManager::GetCurrentTicks() < end))
                    DeActivate();
            }
        } else if (!(CPSManager::GetCurrentTicks() <= deactivationTicks + lifetime)) {
            Terminate();
        }
        UpdateBoundingBox();
    }
}

// A camera's matrix sits at +0x50 of the object the context holds.
struct DrawView {
    unsigned char unknown_0[0x50];
    CMatrix matrix;
};
static inline void SetDiff(CVector3 &r, const CVector3 &a, const CVector3 &b) {
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
}
void CParticleSystem::Draw(CDrawContext &context) {
    if (flags.unknown_31) {
        DrawCommand command;
        CVector3 offset;
        SetDiff(offset, localToWorld.GetPos(), ((DrawView *)context.camera)->matrix.GetPos());
        command.sortKey = (int)(offset.LengthSquared() + definition->contents->data[49]->scalar);
        command.secondKey = 0;
        command.execute = ExecuteDraw;
        command.parameters[0] = this;
        context.AddCommand((ERenderBins)9, command);
    }
}

int CParticleSystem::Attach(ISceneNode &parent, CMatrix *relative, unsigned int id) {
    EffectAttachment::Resolve(*this, parent, id);
    matrix100.Ident();
    if (relative)
        matrix100 = *relative;
    CMatrix world;
    parent.GetTMLocalToWorld(world);
    SetTMLocalToWorld(world);
    Assign(&parent);
    g_scene.Remove(*this);
    g_scene.Add(*this, &parent);
    return 1;
}

int CParticleSystem::Detach() {
    Assign(0);
    attachMatrix = 0;
    return 1;
}

void CParticleSystem::GetTMLocalToWorld(CMatrix &out) const { out = localToWorld; }

void CParticleSystem::GetPosition(CVector3 &v) const { v = localToWorld.GetPos(); }
void CParticleSystem::GetRightward(CVector3 &v) const { v = localToWorld.GetRight(); }
void CParticleSystem::GetForward(CVector3 &v) const { v = localToWorld.GetFront(); }
void CParticleSystem::GetUpward(CVector3 &v) const { v = localToWorld.GetUp(); }

static inline float PlaneDistance(const CPlane &plane, const CVector3 &point) {
    return VisibilityDot(plane.normal, point) - plane.distance;
}

static inline void ScaleAxis(CVector3 &dest, CVector3 axis, float size) {
    CollisionScale(dest, axis, size);
}

static inline int IsBoxVisible(const CVolBox &box, CDrawContext &context) {
    CVector3 a0, a1, a2;
    float x = box.halfWidth, y = box.halfDepth, z = box.halfHeight;
    ScaleAxis(a0, box.axisX, x);
    ScaleAxis(a1, box.axisY, y);
    ScaleAxis(a2, box.axisZ, z);
    const CPlane *plane = context.camera->frustum.planes;
    CVector3 c = box.center;
    for (int i = 0; i < 6; ++i, ++plane) {
        float r = (float)fabs(VisibilityDot(a0, plane->normal))
                + (float)fabs(VisibilityDot(a1, plane->normal))
                + (float)fabs(VisibilityDot(a2, plane->normal));
        if (PlaneDistance(*plane, c) > r)
            return 0;
    }
    return 1;
}

int CParticleSystem::IsVisible(CDrawContext &context) const {
    if (!flags.unknown_31)
        return 0;
    CVolBox box;
    CMatrix localToWorld;
    GetLocalToWorld(localToWorld);
    box.SetBasis(CVector3(1, 0, 0), CVector3(0, 1, 0), CVector3(0, 0, 1));
    box.SetCorners(vector40, vector50);
    box.TransformedCopy(box, localToWorld);
    return IsBoxVisible(box, context);
}

unsigned int CParticleSystem::IsDrawEnabled() const { return 1; }
IMovingSceneNode *CParticleSystem::AsMovingNode() { return this; }
const IMovingSceneNode *CParticleSystem::AsMovingNode() const { return this; }
void CParticleSystem::Reset() {}
void CParticleSystem::Halt() {}

// Rotates a vector by the matrix's upper 3x3, ignoring translation. Name is descriptive.
static inline void RotateVector(CVector3 &out, const CMatrix &m, const CVector3 &v) {
    CVector3 r;
    r.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x;
    r.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y;
    r.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z;
    out = r;
}
// Re-expresses the definition's acceleration and the system's velocity vectors in local space.
static inline void UpdateLocalVectors(CParticleSystem *system) {
    CMatrix inverse;
    CVector3 gravity;
    LevelFileContentsStruct_ *contents = system->definition->contents;
    gravity.Set(contents->data[19]->scalar, contents->data[20]->scalar, contents->data[21]->scalar);
    inverse.FastInverse(system->localToWorld);
    RotateVector(system->particleAcceleration, inverse, gravity);
    RotateVector(system->acceleration, inverse, system->acceleration);
    RotateVector(system->initialVelocity, inverse, system->initialVelocity);
}
void CParticleSystem::SetTMLocalToWorld(const CMatrix &m) {
    localToWorld = m;
    UpdateLocalVectors(this);
}
void CParticleSystem::PreTransform(const CMatrix &m) {
    CMatrix::s_TempMat = localToWorld;
    localToWorld.Multiply(m, CMatrix::s_TempMat);
    UpdateLocalVectors(this);
}
void CParticleSystem::Transform(const CMatrix &m) {
    CMatrix::s_TempMat = localToWorld;
    localToWorld.Multiply(CMatrix::s_TempMat, m);
    UpdateLocalVectors(this);
}
void CParticleSystem::Move(const CVector3 &offset) {
    localToWorld.Translate(offset);
    UpdateLocalVectors(this);
}
void CParticleSystem::Rotate(const CVector3 &axis, float angle) {
    localToWorld.BuildRot(axis, angle);
    UpdateLocalVectors(this);
}
void CParticleSystem::Pitch(float angle) {
    localToWorld.BuildRotX(angle);
    UpdateLocalVectors(this);
}
void CParticleSystem::Roll(float angle) {
    localToWorld.BuildRotY(angle);
    UpdateLocalVectors(this);
}
void CParticleSystem::Yaw(float angle) {
    localToWorld.BuildRotZ(angle);
    UpdateLocalVectors(this);
}
void CParticleSystem::SetPosition(const CVector3 &position) {
    localToWorld.SetPos(position);
    UpdateLocalVectors(this);
}
void CParticleSystem::SetBasis(const CVector3 &right, const CVector3 &front, const CVector3 &up) {
    localToWorld.SetRight(right);
    localToWorld.SetFront(front);
    localToWorld.SetUp(up);
    UpdateLocalVectors(this);
}

void CParticleSystem::Orthonormalize() { localToWorld.Orthonormalize(); }

void CParticleSystem::Init(CParticleDef *def) {
    definition = def->AsProcDef();
    initialVelocity.Zero();
    acceleration.Zero();
    deactivationTicks = 0.0f;
    flags.unknown_31 = 1;
    flags.active = 1;
    flags.unknown_29 = 0;
    flags.moving = 0;
    flags.rotating = 0;
    flags.destroyable = 1;
    flags.eternal = 0;
    flags.rotating = definition->contents->data[37]->scalar != 0.0f;
    flags.fade = definition->contents->data[47]->scalar != 0.0f &&
                 definition->contents->data[48]->scalar != 0.0f;
    float ticks = CPSManager::GetCurrentTicks();
    startTicks = ticks;
    unknown_154 = ticks;
    unknown_158 = ticks;
    unknown_15c = ticks;
    localToWorld.Ident();
    particleAcceleration.Set(definition->contents->data[19]->scalar,
                             definition->contents->data[20]->scalar,
                             definition->contents->data[21]->scalar);
    seed = MathFunRandomUI32Raw();
    SetupAlphaFade();
    Reload();
}
void CParticleSystem::Reload() {
    flags.eternal = definition->contents->data[5]->scalar == 0.0f;
    CVector3 v;
    CMatrix inverse;
    v.Set(definition->contents->data[19]->scalar,
          definition->contents->data[20]->scalar,
          definition->contents->data[21]->scalar);
    inverse.FastInverse(localToWorld);
    RotateVector(particleAcceleration, inverse, v);
}


// Inline functions of the original's headers, which the compiler inlined nowhere. Every file that calls them wrote a weak
// copy, and the linker kept this file's. Here the headers only declare them.
inline float CVector3::Dot(const CVector3 &o) const { return x * o.x + y * o.y + z * o.z; }

inline void CMatrix::Multiply(const CMatrix &a, const CMatrix &b) { MultiplyRows(row, a, b); }
