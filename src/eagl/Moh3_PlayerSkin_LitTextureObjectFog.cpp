// AI-assisted reconstruction from GR8E69; see docs/Rendering.md.
#include "EAGLRenderMethod.h"
#include "EAGLMaterialLighting.h"
using namespace EAGL;
using namespace EAGLInternal;

extern RenderMethod rm_Moh3_PlayerSkin_LitTextureObjectFog;

// One slot per field below, after "Parameters" in the base class. The constructor is not called in this
// file; the variable names it registers are in the file's string pool, in the order of their slots.
class GeoPrim_Moh3_PlayerSkin_LitTextureObjectFog : public GeoPrim {
  public:
    ParameterSlot palletMatrix, weights, modelViewMatrix, viewMatrix, lightSources, coordinates, normals, uv, texture, state;
    static int gNumVolatiles;
    static unsigned char gDefaultPCode[11];
    static unsigned int gIdentifier;
    static void* gLastVolatileSource;
    static void* gVolatileData;
    static int gNoUploadsConstantSize;
    static int gNoUploadsVariableSize;
    GeoPrim_Moh3_PlayerSkin_LitTextureObjectFog() {
        method = &rm_Moh3_PlayerSkin_LitTextureObjectFog;
        pcode = 0;
        bool found;
        palletMatrix.value = DynamicLoader::GetRegisteredVar("EAGLAnimationBuffer", found);
        modelViewMatrix.value = DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpModelViewMatrix", found);
        viewMatrix.value = DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpViewMatrix", found);
        lightSources.value = DynamicLoader::GetRegisteredVar("g_pMOHLightBlock", found);
    }
};

static char* Moh3_PlayerSkin_LitTextureObjectFog_FieldNames[] = {
    "Parameters", "PalletMatrix", "Weights", "MVMatrix", "ViewMatrix", "LightSources",
    "Coordinates", "Normals", "UV", "Texture", "State", 0
};
static int Moh3_PlayerSkin_LitTextureObjectFog_FieldSizes[] = {16, 4, 16, 64, 64, 112, 6, 3, 4, 88, 60};

// The upload consumes one 16-byte record per iteration of the CTR loop.
extern "C" void SkinGeneratePosAndNormalMatrices(void *records, unsigned int count,
                                                 void *palette, void *transform);

static void CompBlock000Moh3_PlayerSkin_LitTextureObjectFog(PCodeData &data, StaticData &state) {
    SkinGeneratePosAndNormalMatrices(data.parameters[2].value, data.parameters[2].elementCount,
                                     data.parameters[1].value, data.parameters[3].value);
    if (data.resetState) {
        state.state = (GeoPrimState *)data.parameters[10].value;
        bool fogEnabled;
        ContextExtension(Device::Get()->GetCurrentRenderContext())->GetFogEnable(fogEnabled);
        if (fogEnabled) {
            ContextExtension(Device::Get()->GetCurrentRenderContext())->SetFogEnable(false);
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
    CheckAddress(data.displayList, "ASSERT - Display List address is out of bounds\n");
    CallList(data.displayList, data.displayListSize, data.fastDisplayList);
}

int GeoPrim_Moh3_PlayerSkin_LitTextureObjectFog::gNumVolatiles = 0;
// Without an initializer these are common symbols, which the original linker placed.
unsigned int GeoPrim_Moh3_PlayerSkin_LitTextureObjectFog::gIdentifier;
void* GeoPrim_Moh3_PlayerSkin_LitTextureObjectFog::gLastVolatileSource;
void* GeoPrim_Moh3_PlayerSkin_LitTextureObjectFog::gVolatileData;
int GeoPrim_Moh3_PlayerSkin_LitTextureObjectFog::gNoUploadsConstantSize;
int GeoPrim_Moh3_PlayerSkin_LitTextureObjectFog::gNoUploadsVariableSize;
unsigned char GeoPrim_Moh3_PlayerSkin_LitTextureObjectFog::gDefaultPCode[11] = {4, 0, 5, 0, 1, 0, 0, 0, 0, 0, 0};

static void RenderMoh3_PlayerSkin_LitTextureObjectFog(GeoPrim* primitive) {
    static StaticData staticdata = {0};
    PCodeData data;
    data.identifier = &GeoPrim_Moh3_PlayerSkin_LitTextureObjectFog::gIdentifier;
    data.defaultPCode = GeoPrim_Moh3_PlayerSkin_LitTextureObjectFog::gDefaultPCode;
    data.numVolatiles = GeoPrim_Moh3_PlayerSkin_LitTextureObjectFog::gNumVolatiles;
    data.lastVolatileSource = &GeoPrim_Moh3_PlayerSkin_LitTextureObjectFog::gLastVolatileSource;
    data.volatileData = &GeoPrim_Moh3_PlayerSkin_LitTextureObjectFog::gVolatileData;
    data.noUploadsConstantSize = &GeoPrim_Moh3_PlayerSkin_LitTextureObjectFog::gNoUploadsConstantSize;
    data.noUploadsVariableSize = &GeoPrim_Moh3_PlayerSkin_LitTextureObjectFog::gNoUploadsVariableSize;
    ProcessPCode(data, primitive, -1);
    if (data.resetState) {
        GXColor white = {255};
        white.g = 255;white.b = 255;white.a = 255;
        GXSetChanAmbColor(GX_COLOR0A0, white);
        GXSetChanMatColor(GX_COLOR0A0, white);
        TevStage::ResetToDefault();
        TARExtension::ResetTexCoordGens();
    }
    if (data.formatDirty || data.positionIndex8!=staticdata.positionIndex8 || data.normalIndex8!=staticdata.normalIndex8 || data.textureIndex8[0]!=staticdata.textureIndex8[0]) {
        data.fastDisplayList = false;
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
        staticdata.positionIndex8 = data.positionIndex8;
        if (data.positionIndex8) GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
        else GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
        staticdata.normalIndex8 = data.normalIndex8;
        if (data.normalIndex8) GXSetVtxDesc(GX_VA_NRM, GX_INDEX8);
        else GXSetVtxDesc(GX_VA_NRM, GX_INDEX16);
        staticdata.textureIndex8[0] = data.textureIndex8[0];
        if (data.textureIndex8[0]) GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
        else GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
    }
    if (data.formatDirty) {
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_POS, GX_POS_XYZ, GX_S16, 10);
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_NRM, GX_NRM_XYZ, GX_S8, 6);
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_TEX0, GX_TEX_ST, GX_S16, 10);
        TARExtension::SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, 0, GX_PTIDENTITY);
        TARExtension::SetNumTexGens(1);
        GXSetNumChans(0);
        staticdata.vertexFormat = 0x4601;
        staticdata.attributesPerVertex = 3;
        staticdata.preserveVertexFormat = 1;
        GeoPrimStateExtension::SetCurrentVertex(0x4601, -1);
    }
    CheckAddress(data.parameters[6].value, "ASSERT - Coordinate address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_POS, data.parameters[6].value, 6);
    CheckAddress(data.parameters[7].value, "ASSERT - Normal address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_NRM, data.parameters[7].value, 3);
    CheckAddress(data.parameters[8].value, "ASSERT - Texture0 UV address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_TEX0, data.parameters[8].value, 4);
    CompBlock000Moh3_PlayerSkin_LitTextureObjectFog(data, staticdata);
    if (data.variationCode) {
        while (data.variationCode[0]==2) {
            data.parameters[data.variationCode[1]].value = (char*)data.parameters[data.variationCode[1]].value - *(int*)(data.variationCode+2)*CurrentVariation;
            data.variationCode+=6;
        }
    }
}

RenderMethod rm_Moh3_PlayerSkin_LitTextureObjectFog(RenderMoh3_PlayerSkin_LitTextureObjectFog, Moh3_PlayerSkin_LitTextureObjectFog_FieldNames, Moh3_PlayerSkin_LitTextureObjectFog_FieldSizes, "Moh3_PlayerSkin_LitTextureObjectFog");
