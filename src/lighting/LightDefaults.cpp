// AI-assisted reconstruction from GR8E69. See docs/LightVolumes.md.
#include "Light.h"

extern "C" float sqrtf(float);
extern BPDLight g_DefaultLights[4];

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline float GetZ(const CVector3 &v) { return v.z; }

void CLight::SetDefaultLight(EDefaultLights index, const CVector3 &direction, CColor color, float intensity) {
    CVector3 dir(direction);
    Normalize(dir);
    g_DefaultLights[index].direction[0] = dir.x;
    g_DefaultLights[index].direction[1] = dir.y;
    g_DefaultLights[index].direction[2] = GetZ(dir);
    g_DefaultLights[index].color[0] = (unsigned int)color.r * (1.0f / 255.0f);
    g_DefaultLights[index].color[1] = (unsigned int)color.g * (1.0f / 255.0f);
    g_DefaultLights[index].color[2] = (unsigned int)color.b * (1.0f / 255.0f);
    g_DefaultLights[index].intensity = intensity;
}

static inline CMatrix *InitMatrix(CMatrix *m) {
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    return m;
}

static inline void InitColor(LightColor *c) {
    c->r = 0.0f;
    c->g = 0.0f;
    c->b = 0.0f;
    c->a = 1.0f;
}

CLight::CLight()
    : field_18(0), field_1c(0), field_20(0), field_24(0), field_28(0),
      field_2c(0), field_30(0), field_34(0), field_38(0), field_3c(0) {
    InitMatrix(&localToWorld)->GetSlot(0);
    InitMatrix(&attachTransform);
    InitColor(&color);
    field_d8 = 90.0f;
    radius = 10.0f;
}
