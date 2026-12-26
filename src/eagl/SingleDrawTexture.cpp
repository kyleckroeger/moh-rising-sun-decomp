// AI-assisted reconstruction from GR8E69; see docs/Rendering.md.
#include "EAGLRenderMethod.h"
using namespace EAGL;
using namespace EAGLInternal;

extern RenderMethod rm_SingleDrawTexture;

// One slot per field below, after "Parameters" in the base class. The constructor is not called in this
// file; the variable names it registers are in the file's string pool, in the order of their slots.
class GeoPrim_SingleDrawTexture : public GeoPrim {
  public:
    ParameterSlot modelViewMatrix, coordinates, colours, uv, texture, state;
    static int gNumVolatiles;
    static unsigned char gDefaultPCode[13];
    static unsigned int gIdentifier;
    static void* gLastVolatileSource[3];
    static void* gVolatileData[3];
    static int gNoUploadsConstantSize;
    static int gNoUploadsVariableSize;
    GeoPrim_SingleDrawTexture() {
        method = &rm_SingleDrawTexture;
        pcode = 0;
        bool found;
        modelViewMatrix.value = DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpModelViewMatrix", found);
    }
};

static char* SingleDrawTexture_FieldNames[] = {
    "Parameters", "MVMatrix", "Coordinates", "Colours", "UV", "Texture", "State", 0
};
static int SingleDrawTexture_FieldSizes[] = {16, 64, 12, 4, 8, 88, 60};

static void CompBlock000SingleDrawTexture(PCodeData& data, StaticData& state) {
    if (data.resetState) {
        state.state = (GeoPrimState*)data.parameters[6].value;
        bool fogEnabled;
        ContextExtension(Device::Get()->GetCurrentRenderContext())->GetFogEnable(fogEnabled);
        if (fogEnabled) ContextExtension(Device::Get()->GetCurrentRenderContext())->SetFogEnable(false);
        Transform transform = *(Transform*)data.parameters[1].value;
        Transform::Transpose(transform, transform);
        GXLoadPosMtxImm(transform.m, GX_PNMTX0);
        GXSetCurrentMtx(GX_PNMTX0);
        if (state.vertexColours) {
            GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
            GXSetChanCtrl(GX_COLOR1A1, 0, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
        } else {
            GXSetNumChans(1);
            GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
            GXSetChanCtrl(GX_COLOR1A1, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
        }
        TevStage::SetPS2StyleOverBright(false, false);
        ((GeoPrimStateExtension*)state.state)->Use();
        if (!state.preserveVertexFormat) GeoPrimStateExtension::SetCurrentVertex(state.vertexFormat, 3);
    }
    if (data.textureDirty[0]) ((TAR*)data.parameters[5].value)->Use();
    CheckAddress(data.displayList, "ASSERT - Display List address is out of bounds\n");
    DrawPrimitive(data, state);
}

int GeoPrim_SingleDrawTexture::gNumVolatiles = 3;
// Without an initializer these are common symbols, which the original linker placed.
unsigned int GeoPrim_SingleDrawTexture::gIdentifier;
void* GeoPrim_SingleDrawTexture::gLastVolatileSource[3];
void* GeoPrim_SingleDrawTexture::gVolatileData[3];
int GeoPrim_SingleDrawTexture::gNoUploadsConstantSize;
int GeoPrim_SingleDrawTexture::gNoUploadsVariableSize;
unsigned char GeoPrim_SingleDrawTexture::gDefaultPCode[13] = {4, 0, 3, 2, 12, 3, 4, 4, 8, 255, 255, 0, 0};

static void RenderSingleDrawTexture(GeoPrim* primitive) {
    static StaticData staticdata = {0};
    PCodeData data;
    data.identifier = &GeoPrim_SingleDrawTexture::gIdentifier;
    data.defaultPCode = GeoPrim_SingleDrawTexture::gDefaultPCode;
    data.numVolatiles = GeoPrim_SingleDrawTexture::gNumVolatiles;
    data.lastVolatileSource = GeoPrim_SingleDrawTexture::gLastVolatileSource;
    data.volatileData = GeoPrim_SingleDrawTexture::gVolatileData;
    data.noUploadsConstantSize = &GeoPrim_SingleDrawTexture::gNoUploadsConstantSize;
    data.noUploadsVariableSize = &GeoPrim_SingleDrawTexture::gNoUploadsVariableSize;
    ProcessPCode(data, primitive, -1);
    if (data.resetState) {
        GXColor white = {255};
        white.g = 255;white.b = 255;white.a = 255;
        GXSetChanAmbColor(GX_COLOR0A0, white);
        GXSetChanMatColor(GX_COLOR0A0, white);
        TevStage::ResetToDefault();
        TARExtension::ResetTexCoordGens();
    }
    if (data.formatDirty || data.positionIndex8!=staticdata.positionIndex8 || data.colourIndex8!=staticdata.colourIndex8 || data.textureIndex8[0]!=staticdata.textureIndex8[0]) {
        data.fastDisplayList = false;
        GXClearVtxDesc();
        staticdata.positionIndex8 = data.positionIndex8;
        if (data.positionIndex8) GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
        else GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
        staticdata.colourIndex8 = data.colourIndex8;
        if (data.colourIndex8) GXSetVtxDesc(GX_VA_CLR0, GX_INDEX8);
        else GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
        staticdata.textureIndex8[0] = data.textureIndex8[0];
        if (data.textureIndex8[0]) GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
        else GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
    }
    if (data.formatDirty) {
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        TARExtension::SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, 0, GX_PTIDENTITY);
        TARExtension::SetNumTexGens(1);
        GXSetNumChans(1);
        staticdata.attributesPerVertex = 3;
        staticdata.vertexFormat = 0x5200;
        staticdata.preserveVertexFormat = 1;
        GeoPrimStateExtension::SetCurrentVertex(0x5200, -1);
        staticdata.vertexColours = 1;
    }
    CheckAddress(GeoPrim_SingleDrawTexture::gVolatileData[0], "ASSERT - Coordinate address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_POS, GeoPrim_SingleDrawTexture::gVolatileData[0], 12);
    CheckAddress(GeoPrim_SingleDrawTexture::gVolatileData[1], "ASSERT - Colour address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_CLR0, GeoPrim_SingleDrawTexture::gVolatileData[1], 4);
    CheckAddress(GeoPrim_SingleDrawTexture::gVolatileData[2], "ASSERT - Texture0 UV address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_TEX0, GeoPrim_SingleDrawTexture::gVolatileData[2], 8);
    CompBlock000SingleDrawTexture(data, staticdata);
    if (data.variationCode) {
        while (data.variationCode[0]==2) {
            data.parameters[data.variationCode[1]].value = (char*)data.parameters[data.variationCode[1]].value - *(int*)(data.variationCode+2)*CurrentVariation;
            data.variationCode+=6;
        }
    }
}

RenderMethod rm_SingleDrawTexture(RenderSingleDrawTexture, SingleDrawTexture_FieldNames, SingleDrawTexture_FieldSizes, "SingleDrawTexture");
