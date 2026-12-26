// AI-assisted reconstruction from GR8E69; see docs/Rendering.md.
#include "EAGLRenderMethod.h"
using namespace EAGL;
using namespace EAGLInternal;

extern RenderMethod rm_SingleDrawGouraud;

// One slot per field below, after "Parameters" in the base class. The constructor is not called in this
// file; the variable names it registers are in the file's string pool, in the order of their slots.
class GeoPrim_SingleDrawGouraud : public GeoPrim {
  public:
    ParameterSlot modelViewMatrix, coordinates, colours, state;
    static int gNumVolatiles;
    static unsigned char gDefaultPCode[9];
    static unsigned int gIdentifier;
    static void* gLastVolatileSource[2];
    static void* gVolatileData[2];
    static int gNoUploadsConstantSize;
    static int gNoUploadsVariableSize;
    GeoPrim_SingleDrawGouraud() {
        method = &rm_SingleDrawGouraud;
        pcode = 0;
        bool found;
        modelViewMatrix.value = DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpModelViewMatrix", found);
    }
};

static char* SingleDrawGouraud_FieldNames[] = {
    "Parameters", "MVMatrix", "Coordinates", "Colours", "State", 0
};
static int SingleDrawGouraud_FieldSizes[] = {16, 64, 12, 4, 60};

static void CompBlock000SingleDrawGouraud(PCodeData& data, StaticData& state) {
    if (data.resetState) {
        state.state = (GeoPrimState*)data.parameters[4].value;
        bool fogEnabled;
        ContextExtension(Device::Get()->GetCurrentRenderContext())->GetFogEnable(fogEnabled);
        if (fogEnabled) ContextExtension(Device::Get()->GetCurrentRenderContext())->SetFogEnable(false);
        Transform transform = *(Transform*)data.parameters[1].value;
        Transform::Transpose(transform, transform);
        GXLoadPosMtxImm(transform.m, GX_PNMTX0);
        GXSetCurrentMtx(GX_PNMTX0);
        TARExtension::SetNumTexGens(0);
        TevStage stage;
        stage.SetTextureMapAndUVs(GX_TEXMAP_NULL, GX_TEXCOORD_NULL);
        stage.SetColourIn(GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
        stage.SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
        stage.Use(0);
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
    CheckAddress(data.displayList, "ASSERT - Display List address is out of bounds\n");
    DrawPrimitive(data, state);
}

int GeoPrim_SingleDrawGouraud::gNumVolatiles = 2;
// Without an initializer these are common symbols, which the original linker placed.
unsigned int GeoPrim_SingleDrawGouraud::gIdentifier;
void* GeoPrim_SingleDrawGouraud::gLastVolatileSource[2];
void* GeoPrim_SingleDrawGouraud::gVolatileData[2];
int GeoPrim_SingleDrawGouraud::gNoUploadsConstantSize;
int GeoPrim_SingleDrawGouraud::gNoUploadsVariableSize;
unsigned char GeoPrim_SingleDrawGouraud::gDefaultPCode[9] = {3, 2, 12, 3, 4, 255, 255, 0, 0};

static void RenderSingleDrawGouraud(GeoPrim* primitive) {
    static StaticData staticdata = {0};
    PCodeData data;
    data.identifier = &GeoPrim_SingleDrawGouraud::gIdentifier;
    data.defaultPCode = GeoPrim_SingleDrawGouraud::gDefaultPCode;
    data.numVolatiles = GeoPrim_SingleDrawGouraud::gNumVolatiles;
    data.lastVolatileSource = GeoPrim_SingleDrawGouraud::gLastVolatileSource;
    data.volatileData = GeoPrim_SingleDrawGouraud::gVolatileData;
    data.noUploadsConstantSize = &GeoPrim_SingleDrawGouraud::gNoUploadsConstantSize;
    data.noUploadsVariableSize = &GeoPrim_SingleDrawGouraud::gNoUploadsVariableSize;
    ProcessPCode(data, primitive, -1);
    if (data.resetState) {
        GXColor white = {255};
        white.g = 255;white.b = 255;white.a = 255;
        GXSetChanAmbColor(GX_COLOR0A0, white);
        GXSetChanMatColor(GX_COLOR0A0, white);
        TevStage::ResetToDefault();
        TARExtension::ResetTexCoordGens();
    }
    if (data.formatDirty || data.positionIndex8!=staticdata.positionIndex8 || data.colourIndex8!=staticdata.colourIndex8) {
        data.fastDisplayList = false;
        GXClearVtxDesc();
        staticdata.positionIndex8 = data.positionIndex8;
        if (data.positionIndex8) GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
        else GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
        staticdata.colourIndex8 = data.colourIndex8;
        if (data.colourIndex8) GXSetVtxDesc(GX_VA_CLR0, GX_INDEX8);
        else GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
    }
    if (data.formatDirty) {
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        TARExtension::SetNumTexGens(0);
        GXSetNumChans(1);
        staticdata.attributesPerVertex = 2;
        staticdata.vertexFormat = 0x1200;
        staticdata.preserveVertexFormat = 1;
        GeoPrimStateExtension::SetCurrentVertex(0x1200, -1);
        staticdata.vertexColours = 1;
    }
    CheckAddress(GeoPrim_SingleDrawGouraud::gVolatileData[0], "ASSERT - Coordinate address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_POS, GeoPrim_SingleDrawGouraud::gVolatileData[0], 12);
    CheckAddress(GeoPrim_SingleDrawGouraud::gVolatileData[1], "ASSERT - Colour address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_CLR0, GeoPrim_SingleDrawGouraud::gVolatileData[1], 4);
    CompBlock000SingleDrawGouraud(data, staticdata);
    if (data.variationCode) {
        while (data.variationCode[0]==2) {
            data.parameters[data.variationCode[1]].value = (char*)data.parameters[data.variationCode[1]].value - *(int*)(data.variationCode+2)*CurrentVariation;
            data.variationCode+=6;
        }
    }
}

RenderMethod rm_SingleDrawGouraud(RenderSingleDrawGouraud, SingleDrawGouraud_FieldNames, SingleDrawGouraud_FieldSizes, "SingleDrawGouraud");
