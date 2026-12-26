// AI-assisted reconstruction from GR8E69; see docs/Rendering.md.
#include "EAGLRenderMethod.h"
#include "EAGLMaterialLighting.h"
using namespace EAGL;
using namespace EAGLInternal;

extern RenderMethod rm_Moh3_Msh_Color;

// One slot per field below, after "Parameters" in the base class. The constructor is not called in this
// file; the variable names it registers are in the file's string pool, in the order of their slots.
class GeoPrim_Moh3_Msh_Color : public GeoPrim {
  public:
    ParameterSlot modelViewMatrix, viewMatrix, lightSources, coordinates, colours, state, computationIndex;
    static int gNumVolatiles;
    static unsigned char gDefaultPCode[2];
    static unsigned int gIdentifier;
    static void* gLastVolatileSource;
    static void* gVolatileData;
    static int gNoUploadsConstantSize;
    static int gNoUploadsVariableSize;
    GeoPrim_Moh3_Msh_Color() {
        method = &rm_Moh3_Msh_Color;
        pcode = 0;
        bool found;
        modelViewMatrix.value = DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpModelViewMatrix", found);
        viewMatrix.value = DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpViewMatrix", found);
        lightSources.value = DynamicLoader::GetRegisteredVar("g_pMOHLightBlock", found);
    }
};

static char* Moh3_Msh_Color_FieldNames[] = {
    "Parameters", "MVMatrix", "ViewMatrix", "LightSources", "Coordinates", "Colours", "State",
    "ComputationIndex", 0
};
static int Moh3_Msh_Color_FieldSizes[] = {16, 64, 64, 112, 6, 4, 60, 4};

static void CompBlock003Moh3_Msh_Color(PCodeData& data, StaticData& state) {
    state.state = (GeoPrimState*)data.parameters[6].value;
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
    TevStage::SetPS2StyleOverBright(true, false);
    ((GeoPrimStateExtension*)state.state)->Use();
    if (!state.preserveVertexFormat) GeoPrimStateExtension::SetCurrentVertex(state.vertexFormat, 3);
    CheckAddress(data.displayList, "ASSERT - Display List address is out of bounds\n");
    DrawPrimitive(data, state);
}

static void CompBlock004Moh3_Msh_Color(PCodeData &data, StaticData &state) {
    state.state = (GeoPrimState *)data.parameters[6].value;
    Transform transform = *(Transform *)data.parameters[1].value;
    Transform::Transpose(transform, transform);
    GXLoadPosMtxImm(transform.m, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    Transform normals = *(Transform *)data.parameters[1].value;
    Transform::Transpose(normals, normals);
    GXLoadNrmMtxImm(normals.m, GX_PNMTX0);
    TARExtension::SetNumTexGens(0);
    TevStage stage;
    stage.SetTextureMapAndUVs(GX_TEXMAP_NULL, GX_TEXCOORD_NULL);
    stage.SetColourIn(GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
    stage.SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
    stage.Use(0);
    unsigned int index = 0;
    unsigned int mask = 0;
    unsigned int bit = 1;
    MaterialLightData *lights = (MaterialLightData *)data.parameters[3].value;
    Transform view = *(Transform *)data.parameters[2].value;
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
    GXSetChanCtrl(GX_COLOR0, 1, GX_SRC_REG, GX_SRC_VTX, mask, GX_DF_CLAMP, GX_AF_NONE);
    GXSetChanCtrl(GX_ALPHA0, 0, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
    TevStage::SetPS2StyleOverBright(true, false);
    ((GeoPrimStateExtension *)state.state)->Use();
    if (!state.preserveVertexFormat)
        GeoPrimStateExtension::SetCurrentVertex(state.vertexFormat, 3);
    CheckAddress(data.displayList, "ASSERT - Display List address is out of bounds\n");
    DrawPrimitive(data, state);
}

int GeoPrim_Moh3_Msh_Color::gNumVolatiles = 0;
// Without an initializer these are common symbols, which the original linker placed.
unsigned int GeoPrim_Moh3_Msh_Color::gIdentifier;
void* GeoPrim_Moh3_Msh_Color::gLastVolatileSource;
void* GeoPrim_Moh3_Msh_Color::gVolatileData;
int GeoPrim_Moh3_Msh_Color::gNoUploadsConstantSize;
int GeoPrim_Moh3_Msh_Color::gNoUploadsVariableSize;
unsigned char GeoPrim_Moh3_Msh_Color::gDefaultPCode[2] = {0, 0};

static inline void EmptyBlock(PCodeData&, StaticData&) {}

static void RenderMoh3_Msh_Color(GeoPrim* primitive) {
    static StaticData staticdata = {0};
    PCodeData data;
    data.identifier = &GeoPrim_Moh3_Msh_Color::gIdentifier;
    data.defaultPCode = GeoPrim_Moh3_Msh_Color::gDefaultPCode;
    data.numVolatiles = GeoPrim_Moh3_Msh_Color::gNumVolatiles;
    data.lastVolatileSource = &GeoPrim_Moh3_Msh_Color::gLastVolatileSource;
    data.volatileData = &GeoPrim_Moh3_Msh_Color::gVolatileData;
    data.noUploadsConstantSize = &GeoPrim_Moh3_Msh_Color::gNoUploadsConstantSize;
    data.noUploadsVariableSize = &GeoPrim_Moh3_Msh_Color::gNoUploadsVariableSize;
    ProcessPCode(data, primitive, 7);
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
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_POS, GX_POS_XYZ, GX_S16, 8);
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
    case 3: CompBlock003Moh3_Msh_Color(data, staticdata);break;
    case 4: CompBlock004Moh3_Msh_Color(data, staticdata);break;
    }
    if (data.variationCode) {
        while (data.variationCode[0]==2) {
            data.parameters[data.variationCode[1]].value = (char*)data.parameters[data.variationCode[1]].value - *(int*)(data.variationCode+2)*CurrentVariation;
            data.variationCode+=6;
        }
    }
}

RenderMethod rm_Moh3_Msh_Color(RenderMoh3_Msh_Color, Moh3_Msh_Color_FieldNames, Moh3_Msh_Color_FieldSizes, "Moh3_Msh_Color");
