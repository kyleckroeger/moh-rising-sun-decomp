// AI-assisted reconstruction from GR8E69. See docs/LightVolumes.md.
#include "LightVolumeManager.h"
#include "Light.h"
extern "C" float sqrtf(float);

static BPDLight g_BlendLights[4] = {
    {1, {}, {}, {16, 16, 16}, 1},
    {2, {}, {}, {}, 1},
    {2, {}, {0, 0, 1}, {64, 64, 64}, 1},
    {2, {}, {0, 1, 0}, {128, 128, 128}, 1}
};
static BPDLightVolume g_BlendLightVolume = {{}, {}, 0, 0, 4, g_BlendLights};

static inline float GetZ(const CVector3 &v) { return v.z; }

BPDLightVolume *CLightVolumeManager::GetVolume() const {
    if (!previous)
        return volumes[0] ? volumes[0] : CLight::GetDefaultLightVolume();

    int i;
    for (i = 0; i < 4; ++i) {
        g_BlendLights[i].intensity = 0.0f;
        g_BlendLights[i].color[0] = 0.0f;
        g_BlendLights[i].color[1] = 0.0f;
        g_BlendLights[i].color[2] = 0.0f;
        g_BlendLights[i].direction[0] = 0.0f;
        g_BlendLights[i].direction[1] = 0.0f;
        g_BlendLights[i].direction[2] = 0.0f;
    }
    int slot = 1;
    BPDLight *light = previous->lights;
    for (i = 0; i < previous->lightCount; ++i, ++light) {
        float weight = light->intensity * transitionRemaining / transitionDuration;
        if (light->type == 1) {
            g_BlendLights[0].intensity = 1.0f;
            g_BlendLights[0].color[0] = light->color[0] * weight;
            g_BlendLights[0].color[1] = light->color[1] * weight;
            g_BlendLights[0].color[2] = light->color[2] * weight;
        } else {
            g_BlendLights[slot].intensity = 1.0f;
            g_BlendLights[slot].color[0] = light->color[0] * weight;
            g_BlendLights[slot].color[1] = light->color[1] * weight;
            g_BlendLights[slot].color[2] = light->color[2] * weight;

            g_BlendLights[slot].direction[0] = light->direction[0];
            g_BlendLights[slot].direction[1] = light->direction[1];
            g_BlendLights[slot].direction[2] = light->direction[2];
            ++slot;
        }
    }

    BPDLightVolume *current = volumes[0];
    if (!current)
        current = CLight::GetDefaultLightVolume();
    slot = 1;
    light = current->lights;
    for (i = 0; i < current->lightCount; ++i, ++light) {
        float weight = light->intensity * (1.0f - transitionRemaining / transitionDuration);
        if (light->type == 1) {
            if (g_BlendLights[0].intensity != 0.0f) {
                g_BlendLights[0].color[0] += light->color[0] * weight;
                g_BlendLights[0].color[1] += light->color[1] * weight;
                g_BlendLights[0].color[2] += light->color[2] * weight;
            } else {
                g_BlendLights[0].intensity = 1.0f;
                g_BlendLights[0].color[0] = light->color[0] * weight;
                g_BlendLights[0].color[1] = light->color[1] * weight;
                g_BlendLights[0].color[2] = light->color[2] * weight;
            }
        } else {
            if (g_BlendLights[slot].intensity != 0.0f) {
                g_BlendLights[slot].color[0] += light->color[0] * weight;
                g_BlendLights[slot].color[1] += light->color[1] * weight;
                g_BlendLights[slot].color[2] += light->color[2] * weight;
                CVector3 delta(light->direction[0] - g_BlendLights[slot].direction[0],
                               light->direction[1] - g_BlendLights[slot].direction[1],
                               light->direction[2] - g_BlendLights[slot].direction[2]);
                delta *= weight;
                delta += CVector3(g_BlendLights[slot].direction[0], g_BlendLights[slot].direction[1],
                                  g_BlendLights[slot].direction[2]);
                float length = sqrtf(delta.LengthSquared());
                if (length != 0.0f)
                    delta *= 1.0f / length;
                g_BlendLights[slot].direction[0] = delta.x;
                g_BlendLights[slot].direction[1] = delta.y;
                g_BlendLights[slot].direction[2] = GetZ(delta);
            } else {
                g_BlendLights[slot].intensity = 1.0f;
                g_BlendLights[slot].color[0] = light->color[0] * weight;
                g_BlendLights[slot].color[1] = light->color[1] * weight;
                g_BlendLights[slot].color[2] = light->color[2] * weight;

                g_BlendLights[slot].direction[0] = light->direction[0];
                g_BlendLights[slot].direction[1] = light->direction[1];
                g_BlendLights[slot].direction[2] = light->direction[2];
            }
            ++slot;
        }
    }
    return &g_BlendLightVolume;
}
