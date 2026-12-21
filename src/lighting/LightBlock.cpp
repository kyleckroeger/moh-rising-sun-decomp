// AI-assisted GR8E69 reconstruction. See docs/LightVolumes.md.
#include "Light.h"
#include "DrawContext.h"
extern "C" float sqrtf(float);
// The original call clears CR1 immediately before memset.
extern "C" void *memset(void *, int, unsigned int, ...);

// The retained light.cpp helper is compiled with light_clamp.
float Clamp0to1(const float &);
struct LightDirection {
    float x, y, z, w;
};
struct LightChannels {
    float a, r, g, b;
    LightChannels() {}
    LightChannels(float red, float green, float blue, float alpha) : a(alpha), r(red), g(green), b(blue) {}
};
struct BlockColor {
    float r, g, b, a;
};
struct ObjectLightBlock {
    LightDirection dirs[3];
    BlockColor colors[3];
    BlockColor ambient;
};
static ObjectLightBlock g_MOHLightBlock;
struct VisibleLights {
    CLight **items;
    int unknown, count;
    CLight **begin() const { return items; }
    CLight **end() const { return items + count; }
};
static inline void SetAmbient(const LightChannels &color) {
    g_MOHLightBlock.ambient.r = color.r;
    g_MOHLightBlock.ambient.g = color.g;
    g_MOHLightBlock.ambient.b = color.b;
    g_MOHLightBlock.ambient.a = color.a;
}
static inline void SetLight(ObjectLightBlock &block, int i, const LightDirection &v,
                            const LightChannels &c) {
    block.dirs[i] = v;
    block.colors[i].r = c.r;
    block.colors[i].g = c.g;
    block.colors[i].b = c.b;
    block.colors[i].a = c.a;
}
static inline float Luma(float r, float g, float b) {
    return r * 0.3f + g * 0.59f + b * 0.11f;
}
static inline void DirectionOf(LightDirection &v, float x, float y, float z, float w = 1.0f) {
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = w;
}
static inline VisibleLights &Visible(CDrawContext *ctx) {
    return *(VisibleLights *)ctx->visibleLists[0];
}

void CLight::SetLightBlock(BPDLightVolume *volume, CDrawContext *context, float alpha) {
    LightDirection direction;
    int dimmest = 0, slot = 0;
    float fillR, fillG, fillB;
    fillR = 0.0f;
    fillG = 0.0f;
    fillB = 0.0f;
    float lowest = 3.402823466e38f; // FLT_MAX
    if (volume) {
        BPDLight *light = volume->lights;
        for (int i = 0; i < volume->lightCount; i++, light++) {
            switch (light->type) {
            case 0:
                break;
            case 1: {
                float r = light->intensity * light->color[0], g = light->intensity * light->color[1],
                      b = light->intensity * light->color[2];
                float ar = r * 0.5f, ag = g * 0.5f, ab = b * 0.5f;
                fillR = r * 1.75f;
                fillG = g * 1.75f;
                fillB = b * 1.75f;
                LightChannels color(Clamp0to1(ar), Clamp0to1(ag), Clamp0to1(ab), Clamp0to1(alpha));
                SetAmbient(color);
                break;
            }
            case 2: {
                DirectionOf(direction, light->direction[0], light->direction[1], light->direction[2]);
                float r = light->intensity * light->color[0], g = light->intensity * light->color[1],
                      b = light->intensity * light->color[2];
                float brightness = Luma(r, g, b);
                if (!(brightness > lowest)) {
                    dimmest = slot;
                    lowest = brightness;
                }
                if (brightness <= 0.0f) {
                    break;
                }
                LightChannels color(Clamp0to1(r), Clamp0to1(g), Clamp0to1(b), Clamp0to1(alpha));
                SetLight(g_MOHLightBlock, slot, direction, color);
                ++slot;
                break;
            }
            }
        }
    }
    DirectionOf(direction, 0.8f, 0.566f, 0.2f);
    if (slot <= 1) {
        LightChannels color(Clamp0to1(fillR), Clamp0to1(fillG), Clamp0to1(fillB), Clamp0to1(alpha));
        SetLight(g_MOHLightBlock, slot, direction, color);
        ++slot;
    } else if (!(fillR * 0.3f + fillG * 0.59f + fillB * 0.11f <= lowest)) {
        LightChannels color(Clamp0to1(fillR), Clamp0to1(fillG), Clamp0to1(fillB), Clamp0to1(alpha));
        SetLight(g_MOHLightBlock, dimmest, direction, color);
    }
    // Point lights use free slots before replacing the original slots in reverse order.
    int count = slot;
    int append = 1;
    if (slot == 3) {
        append = 0;
        slot = 2;
    }
    if (context) {
        CVector3 origin, delta, position;
        origin = context->modelView->GetPos();
        for (CLight **it = Visible(context).begin(); it != Visible(context).end(); ++it) {
            CLight *light = *it;
            light->GetPosition(position);
            float distance = position.DistanceSquared(origin);
            float radius = light->radius;
            radius *= radius;
            if (!(distance >= radius)) {
                delta.x = position.x - origin.x;
                delta.y = position.y - origin.y;
                delta.z = position.z - origin.z;
                float d = sqrtf(delta.LengthSquared());
                if (d != 0.0f) {
                    float s = 1.0f / d;
                    delta.x *= s;
                    delta.y *= s;
                    delta.z *= s;
                }
                LightDirection v;
                DirectionOf(v, delta.x, delta.y, delta.z);
                float w = (1.0f - distance / radius) * (1.0f / 255.0f);
                LightChannels color(Clamp0to1(light->color.r * w), Clamp0to1(light->color.g * w),
                                    Clamp0to1(light->color.b * w), Clamp0to1(alpha));
                SetLight(g_MOHLightBlock, slot, v, color);
                if (append) {
                    slot++;
                } else {
                    slot--;
                }
                if (slot < 0) {
                    break;
                }
                if (slot >= 3) {
                    if (!count) {
                        break;
                    }
                    slot = count - 1;
                    append = 0;
                }
            }
        }
    }
    // The reverse pass can only begin after all three slots have been populated.
    if (!append) {
        slot = 3;
    }
    for (int i = slot; i < 3; i++) {
        LightDirection d;
        memset(&d, 0, sizeof(d));
        LightChannels c(0.0f, 0.0f, 0.0f, 1.0f);
        SetLight(g_MOHLightBlock, i, d, c);
    }
}
