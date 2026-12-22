// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#ifndef GAME_EAGL_POINT_LIGHTING_H
#define GAME_EAGL_POINT_LIGHTING_H
#include "EAGLMaterial.h"

namespace EAGLInternal {
struct PointLight {
    float rgb[3];
    float radius;
    float position[3];
    unsigned char unknown_1c[4];
};

} // namespace EAGLInternal

// The index list contains at most four active entries, terminated early by -1.
// Colour channels pass through the target's unsigned byte fast-cast conversion.
// The original functions keep the light, colour and view addresses in registers,
// as they do when this body is written in the function itself. An inline function
// folds those addresses, so the shared text is a macro (inferred). Its own block
// scope is visible in the frame: a later texture transform reuses the light's slot.
#define EAGL_SET_POINT_LIGHTS(lights, indices, lightView) \
    { \
        unsigned int mask = 0; \
        unsigned int bit = 1; \
        GXSetNumChans(1); \
        GXSetChanMatColor(GX_COLOR0A0, WhiteColour()); \
        GXLightObj light; \
        COORD4 positionIn, positionOut; \
        int lightIndex; \
        for (int index = 0; index < 4 && (lightIndex = indices[index]) != -1; ++index) { \
            const PointLight &point = lights[lightIndex]; \
            GXColor colour; \
            colour.a = 255; \
            colour.r = (unsigned char)point.rgb[0]; \
            colour.g = (unsigned char)point.rgb[1]; \
            colour.b = (unsigned char)point.rgb[2]; \
            float radius = point.radius; \
            mask |= bit; \
            GXInitLightColor(&light, colour); \
            const float *pos = point.position; \
            positionIn.x = pos[0]; \
            positionIn.y = pos[1]; \
            positionIn.z = pos[2]; \
            positionIn.w = 1.0f; \
            lightView.TransformPoint(positionIn, positionOut); \
            GXInitLightPos(&light, positionOut.x, positionOut.y, positionOut.z); \
            GXInitLightDir(&light, positionOut.x, positionOut.y, positionOut.z); \
            GXInitLightSpot(&light, 360.0f, GX_SP_FLAT); \
            GXInitLightDistAttn(&light, radius * 0.5f, 0.25f, GX_DA_STEEP); \
            GXLoadLightObjImm(&light, (GXLightID)bit); \
            bit <<= 1; \
        } \
        GXSetChanCtrl(GX_COLOR0, 1, GX_SRC_VTX, GX_SRC_REG, mask, GX_DF_CLAMP, GX_AF_SPOT); \
        GXSetChanCtrl(GX_ALPHA0, 0, GX_SRC_REG, GX_SRC_VTX, mask, GX_DF_NONE, GX_AF_NONE); \
    }

#endif
