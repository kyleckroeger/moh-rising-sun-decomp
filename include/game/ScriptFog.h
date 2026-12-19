#ifndef GAME_SCRIPT_FOG_H
#define GAME_SCRIPT_FOG_H

// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptBuiltins.h"
#include "Fog.h"
#include "Toilet.h"
#include "EAGLMaterial.h"

struct FogChannels {
    unsigned char r, g, b, a;
    FogChannels() : r(0), g(0), b(0), a(255) {}
};

static inline void ReadChannels(LevelFileContentsStruct_ *resource, FogChannels &c) {
    c.r = resource->data[8]->value;
    c.g = resource->data[9]->value;
    c.b = resource->data[10]->value;
}

static inline unsigned int Pack(const FogChannels &c) {
    return (c.r >> 1) << 24 | (c.g >> 1) << 16 | (c.b >> 1) << 8 | (c.a >> 1);
}

static inline void ApplyFog(FogChannels c, float start, float end) {
    g_fog.colour = *(unsigned int *)&c;
    EAGL::Colour colour;
    colour.packed = Pack(c);
    ContextExtension(EAGL::Device::Get()->GetCurrentRenderContext())->SetFogColour(colour);
    g_fog.start = start;
    g_fog.SetW();
    ContextExtension(EAGL::Device::Get()->GetCurrentRenderContext())->SetFogStart(start);
    g_fog.end = end;
    g_fog.SetW();
    ContextExtension(EAGL::Device::Get()->GetCurrentRenderContext())->SetFogEnd(end);
}

#endif
