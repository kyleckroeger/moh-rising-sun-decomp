// AI-assisted GR8E69 reconstruction. See docs/research/particle-drawing.md.
#include "ParticleRecipe.h"
#include "DrawContext.h"
#include "Camera.h"
#include "Color.h"
#include "Screen.h"
#include "EAGLDraw.h"

#ifdef DECOMP_COMPARE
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

struct ParticleVertex {
    CVector3 position;
    float u, v;
    unsigned char unknown18[8];
};
typedef char ParticleVertexStride[sizeof(ParticleVertex) == 32 ? 1 : -1];
extern ParticleVertex particleVertices[4] asm("_15CParticleSystem.m_PVerts");
volatile float particleFifo __attribute__((address(0xcc008000)));

static inline void Emit(const ParticleVertex &vertex, const CColor &color) {
    particleFifo = vertex.position.x;
    particleFifo = vertex.position.y;
    particleFifo = vertex.position.z;
    FIFO8 = color.r;
    FIFO8 = color.g;
    FIFO8 = color.b;
    FIFO8 = color.a;
    particleFifo = vertex.u;
    particleFifo = vertex.v;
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

static inline void TransformDirection(CVector3 &out, const CVector3 &v, const CMatrix &m) {
    out.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x;
    out.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y;
    out.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z;
}

static inline void ToLocal(CVector3 &out, const CVector3 &v, const CMatrix &m) {
    out.x = v.x * m.row[0].x + v.y * m.row[0].y + v.z * m.row[0].z;
    out.y = v.x * m.row[1].x + v.y * m.row[1].y + v.z * m.row[1].z;
    out.z = v.x * m.row[2].x + v.y * m.row[2].y + v.z * m.row[2].z;
}

struct ParticleTint {
    float r, g, b, a;
    void Set(const CColor &c, float alpha) {
        r = c.r;
        g = c.g;
        b = c.b;
        a = alpha;
    }
    void Subtract(const ParticleTint &end, const ParticleTint &start) {
        r = end.r - start.r;
        g = end.g - start.g;
        b = end.b - start.b;
        a = end.a - start.a;
    }
    void Interpolate(const ParticleTint &base, const ParticleTint &step, float t) {
        r = base.r + step.r * t;
        g = base.g + step.g * t;
        b = base.b + step.b * t;
        a = base.a + step.a * t;
    }
};

// Keep the single final float separate from the double-aligned conversion pool.
// The following float belongs to GetSystemInitialVelocity.
static const float seedScale[] __attribute__((section(".rodata.seed"))) = {1.0f / 2147483648.0f};

static inline float RandomFraction() {
    g_CurrentSeed = g_CurrentSeed * 1103515245 + 12345;
    return (float)(g_CurrentSeed & 0x7fffffff) * seedScale[0];
}

static inline void SetupModel(const CMatrix &model) {
    gGlobalModelMatrix = *(const MATRIX4 *)&model;
    Transform transform;
    transform.BuildMatrix(&gGlobalViewProjectionMatrix);
    transform.PrependMatrix(&gGlobalModelMatrix);
    gGlobalModelViewProjectionMatrix = *(MATRIX4 *)&transform;
    transform.BuildMatrix(&gGlobalViewMatrix);
    transform.PrependMatrix(&gGlobalModelMatrix);
    gGlobalModelViewMatrix = *(MATRIX4 *)&transform;
    transform = *(Transform *)&gGlobalModelViewMatrix;
    Transform::Transpose(transform, transform);
    GXLoadPosMtxImm(transform.m, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
    GXSetChanAmbColor(GX_COLOR0A0, WhiteColour());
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
    float projectedWidth = context.sceneCamera->projectionX * 0.2828f;
    g_fSizeScale = (g_DefaultCameraHalfWidth * 0.5f) / projectedWidth;
    switch (GetRenderType()) {
    case 2: g_pStateObj->SetAlphaBlendMode(ABM_BLEND); break;
    case 0: g_pStateObj->SetAlphaBlendMode(ABM_ADD); break;
    case 1: g_pStateObj->SetAlphaBlendMode(ABM_SUBTRACT); break;
    }
    CheckedMatrix model;
    GetLocalToWorld(model);
    CheckedMatrix local;
    GetLocalToWorld(local);

    float fogScale = 1.0f;
    bool fogEnabled = false;
    {
        CVector3 delta, center, eye, rotated;
        TransformDirection(rotated, vector80, local);
        rotated.x += local.row[3].x;
        rotated.y += local.row[3].y;
        rotated.z += local.row[3].z;
        center = rotated;
        context.sceneCamera->GetPosition(eye);
        Difference(delta, center, eye);
        distanceSquared = delta.LengthSquared();
    }
    float fog = 0.0f;
    if (GetFogEnable() && g_pContext->GetFogValue(sqrtf(distanceSquared), fog))
        fogEnabled = true;
    if (fogEnabled) {
        fog = 1.0f - fog;
        g_FogValue[3] = (int)(fog * 255.0f) << 4;
        fogScale = fog * 5.0f;
        if (!(fogScale <= 1.0f))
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
    if (!flags.active && !(last <= deactivationTicks))
        last = deactivationTicks;

    if (throttleParticles) {
        float missed = g_frameDel - (CScreen::m_sTickValue + CScreen::m_sTickValue);
        const float recovery = 3.0f;
        missedFramesAverage = missedFramesAverage * 0.9f + missed * 0.1f;
        if (missedFramesAverage >= throttleThreshold) {
            throttleThreshold = 0.0f;
            if (rate > 1 && !(missed <= 1.0f)) {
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
    CColor c0(0, 0, 0, 255), c1(0, 0, 0, 255), c2(0, 0, 0, 255), c3(0, 0, 0, 255);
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
    alpha0 = alpha0 * alphaScale * fogScale;
    alpha1 = alpha1 * alphaScale * fogScale;
    alpha2 = alpha2 * alphaScale * fogScale;
    size0 *= 2.5f;
    size1 *= 2.5f;
    size0.y *= 0.7f;
    size1.y *= 0.7f;
    Difference(sizeDelta, size1, size0);
    growth -= 1.0f;
    Difference(posDelta, pos1, pos0);
    Difference(velDelta, vel1, vel0);
    rot0 = (rot0 * 3.14159265f) * (life + life);
    rot1 = (rot1 * 3.14159265f) * (life + life);
    float rotDelta = rot1 - rot0;

    ParticleTint tint0, tint1, tint2, tint3, startDelta, endDelta;
    tint0.Set(c0, alpha0);
    tint1.Set(c1, alpha1);
    tint2.Set(c2, alpha2);
    tint3.Set(c3, alpha2);
    startDelta.Subtract(tint1, tint0);
    endDelta.Subtract(tint3, tint2);

    CVector3 right, up, forward;
    ToLocal(right, cameraRight, localToWorld);
    ToLocal(up, cameraUp, localToWorld);
    ToLocal(forward, cameraForward, localToWorld);

    const float secondsPerTick = 1.0f / 60.0f;
    float elapsed = now - unknown_154;
    float age = elapsed / lifeTicks;
    float birthSeconds = (unknown_154 - startTicks) * secondsPerTick;
    float ageSeconds = elapsed * secondsPerTick;
    float birthStep = delay * secondsPerTick;
    float ageStep = -float(delay) * secondsPerTick;
    float fractionStep = -float(delay) / lifeTicks;
    g_CurrentSeed = startSeed;
    SetupModel(model);
    definition->texture->Use();
    TevStages::gTevStages[0].SetColourIn(GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    TevStages::gTevStages[0].SetAlphaIn(GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
    TevStage::SetHardware();

    for (int tick = (int)unknown_154; tick <= last; tick += delay) {
        CVector3 origin, drift, offset;
        Scale(drift, systemAcceleration, birthSeconds * birthSeconds);
        Scale(origin, systemVelocity, birthSeconds);
        origin += drift;
        Scale(offset, particleAccel, ageSeconds * ageSeconds);
        float halfSize = (1.0f + growth * age) * 0.5f;
        float fade = 1.0f;
        if (UseFade()) {
            if (!(age >= fadeIn))
                fade = fadeInScale * age;
            else if (!(age <= fadeOut))
                fade = fadeOutScale * age + fadeOutOffset;
        }

        GXBegin(GX_QUADS, GX_VTXFMT0, rate * 4);
        for (int i = 0; i < rate; ++i) {
            CVector3 pos, vel;
            ParticleTint tint;
            CVector3 size, center;
            {
                ParticleTint start, end, delta;
                start.Interpolate(tint0, startDelta, RandomFraction());
                end.Interpolate(tint2, endDelta, RandomFraction());
                delta.Subtract(end, start);
                tint.Interpolate(start, delta, age);
                tint.a *= fade;
            }
            pos.x = pos0.x + posDelta.x * RandomFraction();
            pos.y = pos0.y + posDelta.y * RandomFraction();
            pos.z = pos0.z + posDelta.z * RandomFraction();
            vel.x = vel0.x + velDelta.x * RandomFraction();
            vel.y = vel0.y + velDelta.y * RandomFraction();
            vel.z = vel0.z + velDelta.z * RandomFraction();
            size.x = size0.x + sizeDelta.x * RandomFraction();
            size.y = size0.y + sizeDelta.y * RandomFraction();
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
                CVector3 temp;
                TransformDirection(temp, right, rotation);
                Scale(side, temp, halfSize * size.x);
                TransformDirection(temp, up, rotation);
                Scale(top, temp, halfSize * size.y);
            }
            ParticleVertex *v = particleVertices;
            v[0].position.Set(center.x - side.x + top.x, center.y - side.y + top.y, center.z - side.z + top.z);
            v[1].position.Set(center.x + side.x + top.x, center.y + side.y + top.y, center.z + side.z + top.z);
            v[2].position.Set(center.x + side.x - top.x, center.y + side.y - top.y, center.z + side.z - top.z);
            v[3].position.Set(center.x - side.x - top.x, center.y - side.y - top.y, center.z - side.z - top.z);
            CColor color((int)tint.r, (int)tint.g, (int)tint.b, (int)tint.a);
            Emit(v[0], color);
            Emit(v[1], color);
            Emit(v[2], color);
            Emit(v[3], color);
        }
        GXEnd();
        birthSeconds += birthStep;
        ageSeconds += ageStep;
        age += fractionStep;
    }
}
#endif
