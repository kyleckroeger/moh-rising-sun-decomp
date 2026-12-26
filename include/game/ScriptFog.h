#ifndef GAME_SCRIPT_FOG_H
#define GAME_SCRIPT_FOG_H

// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptBuiltins.h"
#include "Fog.h"
#include "Toilet.h"
#include "EAGLMaterial.h"

static inline void ReadChannels(LevelFileContentsStruct_ *resource, CColor &c) {
    c.r = resource->data[8]->value;
    c.g = resource->data[9]->value;
    c.b = resource->data[10]->value;
}

static inline unsigned int Pack(const CColor &c) {
    return (c.r >> 1) << 24 | (c.g >> 1) << 16 | (c.b >> 1) << 8 | (c.a >> 1);
}

static inline void ApplyFog(CColor c, float start, float end) {
    CFog &fog = g_fog;
    fog.colour = c;
    EAGL::Colour colour;
    colour.packed = Pack(c);
    ContextExtension(EAGL::Device::Get()->GetCurrentRenderContext())->SetFogColour(colour);
    fog.start = start;
    fog.SetW();
    ContextExtension(EAGL::Device::Get()->GetCurrentRenderContext())->SetFogStart(start);
    fog.end = end;
    fog.SetW();
    ContextExtension(EAGL::Device::Get()->GetCurrentRenderContext())->SetFogEnd(end);
}

#endif
