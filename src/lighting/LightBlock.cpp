// AI-assisted partial reconstruction from GR8E69. See docs/LightVolumes.md.
#if defined(DECOMP_COMPARE)
#include "Light.h"
#include "DrawContext.h"
#include <string.h>

extern "C" float sqrtf(float);
float Clamp0to1(const float &);

struct Direction {
    float x, y, z, w;
    void Set(float vx, float vy, float vz) {
        x = vx;
        y = vy;
        z = vz;
        w = 1.0f;
    }
};

struct BlockColor {
    float r, g, b, a;
};

struct LightBlock {
    Direction directions[3];
    BlockColor colors[3];
    BlockColor ambient;
};
static LightBlock g_MOHLightBlock;

// The list header is observed through the pointer at draw-context offset 0xf0.
struct VisibleLights {
    CLight **lights;
    int unknown04;
    int count;
};

static inline VisibleLights *Visible(CDrawContext *context) {
    return (VisibleLights *)context->visibleLists[0];
}

struct ColorSample {
    float a, r, g, b;
    ColorSample(float red, float green, float blue, float alpha) : a(alpha), r(red), g(green), b(blue) {}
    ColorSample() : a(1.0f), r(0.0f), g(0.0f), b(0.0f) {}
};

static inline void SetColor(LightBlock &block, const ColorSample &source) {
    block.ambient.r = source.r;
    block.ambient.g = source.g;
    block.ambient.b = source.b;
    block.ambient.a = source.a;
}

static inline void SetLight(LightBlock &block, int index, const Direction &direction, const ColorSample &color) {
    block.directions[index] = direction;
    block.colors[index].r = color.r;
    block.colors[index].g = color.g;
    block.colors[index].b = color.b;
    block.colors[index].a = color.a;
}

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline float Brightness(float r, float g, float b) {
    return r * 0.3f + g * 0.59f + b * 0.11f;
}

void CLight::SetLightBlock(BPDLightVolume *volume, CDrawContext *context, float alpha) {
    Direction direction;
    float red = 0.0f, green = 0.0f, blue = 0.0f;
    float minimum = 3.4028234663852886e38f;
    int weakest = 0;
    int count = 0;
    if (volume) {
        BPDLight *light = volume->lights;
        for (int i = 0; i < volume->lightCount; ++i, ++light) {
            switch (light->type) {
            case 0:
                break;
            case 1: {
                const float ambientScale = 0.5f;
                const float scale = 1.75f;
                float r = light->intensity * light->color[0];
                float g = light->intensity * light->color[1];
                float b = light->intensity * light->color[2];
                red = r * scale;
                green = g * scale;
                blue = b * scale;
                r *= ambientScale;
                g *= ambientScale;
                b *= ambientScale;
                SetColor(g_MOHLightBlock, ColorSample(Clamp0to1(r), Clamp0to1(g), Clamp0to1(b), Clamp0to1(alpha)));
                break;
            }
            case 2: {
                direction.Set(light->direction[0], light->direction[1], light->direction[2]);
                float r = light->intensity * light->color[0];
                float g = light->intensity * light->color[1];
                float b = light->intensity * light->color[2];
                float brightness = Brightness(r, g, b);
                if (!(brightness > minimum)) {
                    weakest = count;
                    minimum = brightness;
                }
                if (!(brightness <= 0.0f)) {
                    ColorSample color(Clamp0to1(r), Clamp0to1(g), Clamp0to1(b), Clamp0to1(alpha));
                    SetLight(g_MOHLightBlock, count, direction, color);
                    ++count;
                }
                break;
            }
            }
        }
    }

    direction.Set(0.8f, 0.566f, 0.2f);
    if (count < 2) {
        ColorSample color(Clamp0to1(red), Clamp0to1(green), Clamp0to1(blue), Clamp0to1(alpha));
        SetLight(g_MOHLightBlock, count, direction, color);
        ++count;
    } else if (!(Brightness(red, green, blue) <= minimum)) {
        ColorSample color(Clamp0to1(red), Clamp0to1(green), Clamp0to1(blue), Clamp0to1(alpha));
        SetLight(g_MOHLightBlock, weakest, direction, color);
    }

    int initialCount = count;
    int adding = 1;
    if (count == 3) {
        adding = 0;
        count = 2;
    }
    if (context) {
        CVector3 point, delta, position;
        point = context->modelView->GetPos();
        for (CLight **it = Visible(context)->lights;
             it != Visible(context)->lights + Visible(context)->count; ++it) {
            CLight *light = *it;
            light->GetPosition(position);
            float distance = position.DistanceSquared(point);
            float radius = light->radius * light->radius;
            if (!(distance >= radius)) {
                Subtract(delta, position, point);
                float length = sqrtf(delta.LengthSquared());
                if (length != 0.0f)
                    delta *= 1.0f / length;
                float intensity = (1.0f - distance / radius) * (1.0f / 255.0f);
                Direction local;
                local.Set(delta.x, delta.y, delta.z);
                SetLight(g_MOHLightBlock, count, local,
                         ColorSample(Clamp0to1(light->color.r * intensity),
                                     Clamp0to1(light->color.g * intensity),
                                     Clamp0to1(light->color.b * intensity), Clamp0to1(alpha)));
                if (adding)
                    ++count;
                else
                    --count;
                if (count < 0)
                    break;
                if (count > 2) {
                    if (!initialCount)
                        break;
                    count = initialCount - 1;
                    adding = 0;
                }
            }
        }
    }
    if (!adding)
        count = 3;
    for (int i = count; i < 3; ++i) {
        Direction empty;
        memset(&empty, 0, sizeof(empty));
        ColorSample black;
        SetLight(g_MOHLightBlock, i, empty, black);
    }
}
#endif
