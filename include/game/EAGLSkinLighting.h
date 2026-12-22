// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
// The two wrappers select the file-local block symbol and the required fog state.
#ifndef MOH_EAGL_SKIN_LIGHTING_H
#define MOH_EAGL_SKIN_LIGHTING_H
#include "EAGLMaterialLighting.h"

// The upload consumes one 16-byte record per iteration of the CTR loop.
extern "C" void SkinGeneratePosAndNormalMatrices(void *records, unsigned int count,
                                                 void *palette, void *transform);

using namespace EAGLInternal;

static void EAGL_SKIN_BLOCK(PCodeData &data, StaticData &state) {
    using namespace EAGL;
    SkinGeneratePosAndNormalMatrices(data.parameters[2].value, data.parameters[2].elementCount,
                                     data.parameters[1].value, data.parameters[3].value);
    if (data.resetState) {
        state.state = (GeoPrimState *)data.parameters[10].value;
        bool fogEnabled;
        ContextExtension(Device::Get()->GetCurrentRenderContext())->GetFogEnable(fogEnabled);
        if (EAGL_SKIN_FOG ? !fogEnabled : fogEnabled) {
            ContextExtension(Device::Get()->GetCurrentRenderContext())->SetFogEnable(EAGL_SKIN_FOG);
        }
        unsigned int index = 0;
        unsigned int mask = 0;
        unsigned int bit = 1;
        MaterialLightData *lights = (MaterialLightData *)data.parameters[5].value;
        Transform view = *(Transform *)data.parameters[4].value;
        view.m[3][0] = 0.0f;
        view.m[3][1] = 0.0f;
        view.m[3][2] = 0.0f;
        view.m[3][3] = 1.0f;
        GXSetNumChans(1);
        GXSetChanMatColor(GX_COLOR0A0, WhiteColour());
        GXColor ambient;
        ambient.a = 255;
        ambient.r = (unsigned char)(lights->ambient[0] * 255.0f);
        ambient.g = (unsigned char)(lights->ambient[1] * 255.0f);
        ambient.b = (unsigned char)(lights->ambient[2] * 255.0f);
        GXSetChanAmbColor(GX_COLOR0A0, ambient);
        {
            GXLightObj light;
            COORD4 direction;
            if (lights->colours[index].rgb[0] != 0.0f || lights->colours[index].rgb[1] != 0.0f ||
                lights->colours[index].rgb[2] != 0.0f) {
                const float distance = 1048576.0f;
                GXColor colour;
                colour.a = 255;
                colour.r = (unsigned char)(lights->colours[index].rgb[0] * 255.0f);
                colour.g = (unsigned char)(lights->colours[index].rgb[1] * 255.0f);
                colour.b = (unsigned char)(lights->colours[index].rgb[2] * 255.0f);
                GXInitLightColor(&light, colour);
                view.TransformPoint(lights->directions[index], direction);
                GXInitLightPos(&light, direction.x * distance, direction.y * distance,
                               direction.z * distance);
                GXLoadLightObjImm(&light, (GXLightID)bit);
                mask |= bit;
            }
            ++index;
            bit <<= 1;
            if (lights->colours[index].rgb[0] != 0.0f || lights->colours[index].rgb[1] != 0.0f ||
                lights->colours[index].rgb[2] != 0.0f) {
                const float distance = 1048576.0f;
                GXColor colour;
                colour.a = 255;
                colour.r = (unsigned char)(lights->colours[index].rgb[0] * 255.0f);
                colour.g = (unsigned char)(lights->colours[index].rgb[1] * 255.0f);
                colour.b = (unsigned char)(lights->colours[index].rgb[2] * 255.0f);
                GXInitLightColor(&light, colour);
                view.TransformPoint(lights->directions[index], direction);
                GXInitLightPos(&light, direction.x * distance, direction.y * distance,
                               direction.z * distance);
                GXLoadLightObjImm(&light, (GXLightID)bit);
                mask |= bit;
            }
            ++index;
            bit <<= 1;
            if (lights->colours[index].rgb[0] != 0.0f || lights->colours[index].rgb[1] != 0.0f ||
                lights->colours[index].rgb[2] != 0.0f) {
                const float distance = 1048576.0f;
                GXColor colour;
                colour.a = 255;
                colour.r = (unsigned char)(lights->colours[index].rgb[0] * 255.0f);
                colour.g = (unsigned char)(lights->colours[index].rgb[1] * 255.0f);
                colour.b = (unsigned char)(lights->colours[index].rgb[2] * 255.0f);
                GXInitLightColor(&light, colour);
                view.TransformPoint(lights->directions[index], direction);
                GXInitLightPos(&light, direction.x * distance, direction.y * distance,
                               direction.z * distance);
                GXLoadLightObjImm(&light, (GXLightID)bit);
                mask |= bit;
            }
        }
        GXSetChanCtrl(GX_COLOR0, 1, GX_SRC_REG, GX_SRC_REG, mask, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_ALPHA0, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
        TevStage::SetPS2StyleOverBright(false, false);
        ((GeoPrimStateExtension *)state.state)->Use();
        if (!state.preserveVertexFormat) {
            GeoPrimStateExtension::SetCurrentVertex(state.vertexFormat, 3);
        }
    }
    if (data.textureDirty[0]) {
        ((TAR *)data.parameters[9].value)->Use();
    }
    TevStage::SetHardware();
    CallList(data.displayList, data.displayListSize, data.fastDisplayList);
}
#endif
