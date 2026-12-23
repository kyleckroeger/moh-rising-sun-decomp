#include "ParticleRecipe.h"
#include "ParticleVertex.h"
#include "DrawContext.h"
#include "Camera.h"
#include "Color.h"
#include "Screen.h"
#include "EAGLDraw.h"

// AI-assisted GR8E69 reconstruction. See docs/research/particle-drawing.md.

using namespace EAGL;
using namespace EAGLInternal;

extern "C" float sqrtf(float);
extern DrawTextured eagl_draw_tex;
extern GeoPrimState *g_pStateObj;
extern CDrawContext *g_pContext;
extern float g_DefaultCameraHalfWidth, g_fSizeScale, g_frameDel;
extern unsigned int g_CurrentSeed;
extern int g_FogValue[4];
// The compiler gave each of these private static objects a numeric suffix.
extern int throttleParticles asm("g_bThrottleParticles.6061");
extern float throttleThreshold asm("throttleThreshold.6062");
extern float missedFramesAverage asm("missedFramesAverage.6063");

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

static inline void Scale(CVector3 &out, const CVector3 &a, float scale) {
    out.x = a.x * scale;
    out.y = a.y * scale;
    out.z = a.z * scale;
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

static inline void SetBlack(CColor &c) {
    c.r = 0;
    c.g = 0;
    c.b = 0;
    c.a = 255;
}

void CParticleSystem::Render(CDrawContext &context) {
    CVector3 cameraRight, cameraUp, cameraForward;
    g_pStateObj = eagl_draw_tex.GetState();
    g_pStateObj->SetTransparencyMethod(TM_ALPHA);
    g_pStateObj->SetAlphaBlendMode(ABM_BLEND);
    g_pStateObj->SetDepthTestMethod(DTM_LEQUAL);
    g_pStateObj->extension.SetZWritesEnable(false);
    g_pStateObj->SetAlphaTestEnable(false);
    g_pStateObj->SetCullEnable(false);

    g_pContext = &context;
    g_pContext->sceneCamera->GetRightward(cameraRight);
    g_pContext->sceneCamera->GetUpward(cameraUp);
    g_pContext->sceneCamera->GetForward(cameraForward);
    const float widthScale = 0.2828f;
    g_fSizeScale = (g_DefaultCameraHalfWidth * 0.5f) / (context.sceneCamera->projectionX * widthScale);
    switch (GetRenderType()) {
    case 2: g_pStateObj->SetAlphaBlendMode(ABM_BLEND); break;
    case 0: g_pStateObj->SetAlphaBlendMode(ABM_ADD); break;
    case 1: g_pStateObj->SetAlphaBlendMode(ABM_SUBTRACT); break;
    }
    CheckedMatrix model;
    GetLocalToWorld(model);
    CheckedMatrix local;
    GetLocalToWorld(local);

    bool fogEnabled = false;
    CVector3 delta, center, eye;
    TransformPoint(center, vector80, local);
    context.sceneCamera->GetPosition(eye);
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

    if (throttleParticles) {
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
    SetBlack(c0);
    SetBlack(c1);
    SetBlack(c2);
    SetBlack(c3);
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
                CheckedMatrix rotation;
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
            CVector3 &v0 = particleVertices[0].position;
            CVector3 &v1 = particleVertices[1].position;
            CVector3 &v2 = particleVertices[2].position;
            CVector3 &v3 = particleVertices[3].position;
            v0.Set(center.x - side.x + top.x, center.y - side.y + top.y, center.z - side.z + top.z);
            v1.Set(center.x + side.x + top.x, center.y + side.y + top.y, center.z + side.z + top.z);
            v2.Set(center.x + side.x - top.x, center.y + side.y - top.y, center.z + side.z - top.z);
            v3.Set(center.x - side.x - top.x, center.y - side.y - top.y, center.z - side.z - top.z);
            Position(particleVertices[0].position.x, particleVertices[0].position.y, particleVertices[0].position.z);
            Color(red, green, blue, alpha);
            TexCoord(particleVertices[0].u, particleVertices[0].v);
            Position(particleVertices[1].position.x, particleVertices[1].position.y, particleVertices[1].position.z);
            Color(red, green, blue, alpha);
            TexCoord(particleVertices[1].u, particleVertices[1].v);
            Position(particleVertices[2].position.x, particleVertices[2].position.y, particleVertices[2].position.z);
            Color(red, green, blue, alpha);
            TexCoord(particleVertices[2].u, particleVertices[2].v);
            Position(particleVertices[3].position.x, particleVertices[3].position.y, particleVertices[3].position.z);
            Color(red, green, blue, alpha);
            TexCoord(particleVertices[3].u, particleVertices[3].v);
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
