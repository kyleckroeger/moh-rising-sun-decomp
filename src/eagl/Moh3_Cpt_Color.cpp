// AI-assisted reconstruction from GR8E69; see docs/Rendering.md.
#include "EAGLRenderMethod.h"
#include "EAGLPointLighting.h"
using namespace EAGL;
using namespace EAGLInternal;

extern RenderMethod rm_Moh3_Cpt_Color;

// One slot per field below, after "Parameters" in the base class. The constructor is not called in this
// file; the variable names it registers are in the file's string pool, in the order of their slots.
class GeoPrim_Moh3_Cpt_Color : public GeoPrim {
  public:
    ParameterSlot modelViewMatrix, viewMatrix, lights, coordinates, colours, state, offset, activeLights, computationIndex;
    static int gNumVolatiles;
    static unsigned char gDefaultPCode[2];
    static unsigned int gIdentifier;
    static void* gLastVolatileSource;
    static void* gVolatileData;
    static int gNoUploadsConstantSize;
    static int gNoUploadsVariableSize;
    GeoPrim_Moh3_Cpt_Color() {
        method = &rm_Moh3_Cpt_Color;
        pcode = 0;
        bool found;
        modelViewMatrix.value = DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpModelViewMatrix", found);
        viewMatrix.value = DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpViewMatrix", found);
        lights.value = DynamicLoader::GetRegisteredVar("Compartment::Lights", found);
    }
};

static char* Moh3_Cpt_Color_FieldNames[] = {
    "Parameters", "MVMatrix", "ViewMatrix", "Lights", "Coordinates", "Colours", "State", "Offset",
    "GeomName_ActiveLights", "GeomName_ComputationIndex", 0
};
static int Moh3_Cpt_Color_FieldSizes[] = {16, 64, 64, 16, 6, 4, 60, 16, 16, 4};

static void CompBlock003Moh3_Cpt_Color(PCodeData& data, StaticData& state) {
    state.state = (GeoPrimState*)data.parameters[6].value;
    Transform view = *(Transform*)data.parameters[2].value;
    Transform transform;
    transform.BuildIdentity();
    float* position = (float*)data.parameters[7].value;
    transform.AppendTranslate(position[0], position[1], position[2]);
    transform.PostMult(view);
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
    TevStage::SetPS2StyleOverBright(true, false);
    ((GeoPrimStateExtension*)state.state)->Use();
    if (!state.preserveVertexFormat) GeoPrimStateExtension::SetCurrentVertex(state.vertexFormat, 3);
    CheckAddress(data.displayList, "ASSERT - Display List address is out of bounds\n");
    DrawPrimitive(data, state);
}

static void CompBlock004Moh3_Cpt_Color(PCodeData& data, StaticData& state) {
    state.state = (GeoPrimState*)data.parameters[6].value;
    Transform view = *(Transform*)data.parameters[2].value;
    Transform transform;
    transform.BuildIdentity();
    float* position = (float*)data.parameters[7].value;
    transform.AppendTranslate(position[0], position[1], position[2]);
    transform.PostMult(view);
    Transform::Transpose(transform, transform);
    GXLoadPosMtxImm(transform.m, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    Transform normal = *(Transform*)data.parameters[1].value;
    Transform::Transpose(normal, normal);
    GXLoadNrmMtxImm(normal.m, GX_PNMTX0);
    TARExtension::SetNumTexGens(0);
    TevStage stage;
    stage.SetTextureMapAndUVs(GX_TEXMAP_NULL, GX_TEXCOORD_NULL);
    stage.SetColourIn(GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
    stage.SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
    stage.Use(0);
    PointLight *lights = (PointLight *)data.parameters[3].value;
    int *indices = (int *)data.parameters[8].value;
    Transform lightView = *(Transform *)data.parameters[2].value;
    EAGL_SET_POINT_LIGHTS(lights, indices, lightView)
    TevStage::SetPS2StyleOverBright(true, false);
    ((GeoPrimStateExtension*)state.state)->Use();
    if (!state.preserveVertexFormat) GeoPrimStateExtension::SetCurrentVertex(state.vertexFormat, 3);
    CheckAddress(data.displayList, "ASSERT - Display List address is out of bounds\n");
    DrawPrimitive(data, state);
}

int GeoPrim_Moh3_Cpt_Color::gNumVolatiles = 0;
// Without an initializer these are common symbols, which the original linker placed.
unsigned int GeoPrim_Moh3_Cpt_Color::gIdentifier;
void* GeoPrim_Moh3_Cpt_Color::gLastVolatileSource;
void* GeoPrim_Moh3_Cpt_Color::gVolatileData;
int GeoPrim_Moh3_Cpt_Color::gNoUploadsConstantSize;
int GeoPrim_Moh3_Cpt_Color::gNoUploadsVariableSize;
unsigned char GeoPrim_Moh3_Cpt_Color::gDefaultPCode[2] = {0, 0};

static inline void EmptyBlock(PCodeData&, StaticData&) {}

static void RenderMoh3_Cpt_Color(GeoPrim* primitive) {
    static StaticData staticdata = {0};
    PCodeData data;
    data.identifier = &GeoPrim_Moh3_Cpt_Color::gIdentifier;
    data.defaultPCode = GeoPrim_Moh3_Cpt_Color::gDefaultPCode;
    data.numVolatiles = GeoPrim_Moh3_Cpt_Color::gNumVolatiles;
    data.lastVolatileSource = &GeoPrim_Moh3_Cpt_Color::gLastVolatileSource;
    data.volatileData = &GeoPrim_Moh3_Cpt_Color::gVolatileData;
    data.noUploadsConstantSize = &GeoPrim_Moh3_Cpt_Color::gNoUploadsConstantSize;
    data.noUploadsVariableSize = &GeoPrim_Moh3_Cpt_Color::gNoUploadsVariableSize;
    ProcessPCode(data, primitive, 9);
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
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_POS, GX_POS_XYZ, GX_U16, 8);
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        TARExtension::SetNumTexGens(0);
        GXSetNumChans(1);
        staticdata.attributesPerVertex = 2;
        staticdata.vertexFormat = 0x1200;
        staticdata.preserveVertexFormat = 1;
        GeoPrimStateExtension::SetCurrentVertex(0x1200, -1);
        staticdata.vertexColours = 1;
    }
    CheckAddress(data.parameters[4].value, "ASSERT - Coordinate address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_POS, data.parameters[4].value, 6);
    CheckAddress(data.parameters[5].value, "ASSERT - Colour address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_CLR0, data.parameters[5].value, 4);
    switch(data.block) {
    case 0: EmptyBlock(data, staticdata);break;
    case 1: EmptyBlock(data, staticdata);break;
    case 2: EmptyBlock(data, staticdata);break;
    case 5: break;
    case 3: CompBlock003Moh3_Cpt_Color(data, staticdata);break;
    case 4: CompBlock004Moh3_Cpt_Color(data, staticdata);break;
    }
    if (data.variationCode) {
        while (data.variationCode[0]==2) {
            data.parameters[data.variationCode[1]].value = (char*)data.parameters[data.variationCode[1]].value - *(int*)(data.variationCode+2)*CurrentVariation;
            data.variationCode+=6;
        }
    }
}

RenderMethod rm_Moh3_Cpt_Color(RenderMoh3_Cpt_Color, Moh3_Cpt_Color_FieldNames, Moh3_Cpt_Color_FieldSizes, "Moh3_Cpt_Color");
