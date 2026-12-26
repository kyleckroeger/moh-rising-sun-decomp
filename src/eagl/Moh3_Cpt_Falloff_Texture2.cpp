// AI-assisted reconstruction from GR8E69; see docs/Rendering.md.
#include "EAGLRenderMethod.h"
using namespace EAGL;
using namespace EAGLInternal;

extern RenderMethod rm_Moh3_Cpt_Falloff_Texture2;

// One slot per field below, after "Parameters" in the base class. The constructor is not called in this
// file; the variable names it registers are in the file's string pool, in the order of their slots.
class GeoPrim_Moh3_Cpt_Falloff_Texture2 : public GeoPrim {
  public:
    ParameterSlot modelViewMatrix, viewMatrix, lights, coordinates, colours, normals, uv, uv1, state, texture, texture1, offset, renderFlags, activeLights, matAnim0, matAnim1, computationIndex;
    static int gNumVolatiles;
    static unsigned char gDefaultPCode[2];
    static unsigned int gIdentifier;
    static void* gLastVolatileSource;
    static void* gVolatileData;
    static int gNoUploadsConstantSize;
    static int gNoUploadsVariableSize;
    GeoPrim_Moh3_Cpt_Falloff_Texture2() {
        method = &rm_Moh3_Cpt_Falloff_Texture2;
        pcode = 0;
        bool found;
        modelViewMatrix.value = DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpModelViewMatrix", found);
        viewMatrix.value = DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpViewMatrix", found);
        lights.value = DynamicLoader::GetRegisteredVar("Compartment::Lights", found);
    }
};

static char* Moh3_Cpt_Falloff_Texture2_FieldNames[] = {
    "Parameters", "MVMatrix", "ViewMatrix", "Lights", "Coordinates", "Colours", "Normals", "UV",
    "UV1", "State", "GeomName_Texture", "GeomName_Texture1", "Offset", "RenderFlags",
    "GeomName_ActiveLights", "GeomName_MatAnim0", "GeomName_MatAnim1", "GeomName_ComputationIndex",
    0
};
static int Moh3_Cpt_Falloff_Texture2_FieldSizes[] = {16, 64, 64, 16, 6, 4, 3, 4, 4, 60, 88, 88, 16, 16, 16, 64, 64, 4};

static void CompBlock003Moh3_Cpt_Falloff_Texture2(PCodeData& data, StaticData& state) {
    state.state = (GeoPrimState*)data.parameters[9].value;
    float fog = ((float*)data.parameters[13].value)[0];
    bool fogEnabled;
    ContextExtension(Device::Get()->GetCurrentRenderContext())->GetFogEnable(fogEnabled);
    if (fog==1.0f && !fogEnabled)
        ContextExtension(Device::Get()->GetCurrentRenderContext())->SetFogEnable(true);
    else if (fog==0.0f && fogEnabled)
        ContextExtension(Device::Get()->GetCurrentRenderContext())->SetFogEnable(false);
    TARExtension::SetNumTexGens(2);
    TevStage::SetNumActiveStages(5);
    TevStage* stages = TevStages::gTevStages;
    stages[1].SetColourOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVREG0);
    stages[1].SetColourIn(GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
    stages[1].SetAlphaOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVREG0);
    stages[1].SetAlphaIn(GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
    stages[2].SetTextureMapAndUVs(GX_TEX_DISABLE, GX_TEXCOORD_NULL);
    stages[2].SetColourSource(GX_COLOR_NULL);
    stages[2].SetColourOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    stages[2].SetColourIn(GX_CC_CPREV, GX_CC_C0, GX_CC_A0, GX_CC_ZERO);
    stages[2].SetAlphaOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    stages[2].SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
    stages[3].SetTextureMapAndUVs(GX_TEX_DISABLE, GX_TEXCOORD_NULL);
    stages[3].SetColourSource(GX_COLOR1A1);
    stages[3].SetColourOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    stages[3].SetColourIn(GX_CC_CPREV, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
    stages[3].SetAlphaOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    stages[3].SetAlphaIn(GX_CA_ZERO, GX_CA_APREV, GX_CA_RASA, GX_CA_ZERO);
    stages[4].SetTextureMapAndUVs(GX_TEX_DISABLE, GX_TEXCOORD_NULL);
    stages[4].SetColourSource(GX_COLOR1A1);
    stages[4].SetColourOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    stages[4].SetColourIn(GX_CC_CPREV, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
    stages[4].SetAlphaOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    stages[4].SetAlphaIn(GX_CA_ZERO, GX_CA_APREV, GX_CA_RASA, GX_CA_ZERO);
    Transform view = *(Transform*)data.parameters[2].value;
    Transform transform;
    transform.BuildIdentity();
    float* position = (float*)data.parameters[12].value;
    transform.AppendTranslate(position[0], position[1], position[2]);
    transform.PostMult(view);
    Transform::Transpose(transform, transform);
    GXLoadPosMtxImm(transform.m, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    Transform normal = *(Transform*)data.parameters[1].value;
    Transform::Transpose(normal, normal);
    GXLoadNrmMtxImm(normal.m, GX_PNMTX0);
    if (state.vertexColours) {
        GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, 0, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
    } else {
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    }
    {
    GXSetNumChans(2);
    GXSetChanMatColor(GX_COLOR1A1, WhiteColour());
    GXColor zero = {0};
    GXSetChanAmbColor(GX_COLOR1A1, zero);
    GXLightObj light;
    GXColor white;
    white.r = 255;white.g = 255;white.b = 255;white.a = 255;
    GXInitLightColor(&light, white);
    GXInitLightPos(&light, 0.0f, 0.0f, 0.0f);
    GXLoadLightObjImm(&light, GX_LIGHT7);
    GXSetChanCtrl(GX_COLOR1, 0, GX_SRC_REG, GX_SRC_REG, GX_LIGHT7, GX_DF_CLAMP, GX_AF_NONE);
    GXSetChanCtrl(GX_ALPHA1, 1, GX_SRC_REG, GX_SRC_REG, GX_LIGHT7, GX_DF_CLAMP, GX_AF_NONE);
    }
    TevStage::SetPS2StyleOverBright(true, false);
    ((GeoPrimStateExtension*)state.state)->Use();
    if (!state.preserveVertexFormat) GeoPrimStateExtension::SetCurrentVertex(state.vertexFormat, 3);
    if (data.textureDirty[0]) ((TAR*)data.parameters[10].value)->Use();
    Transform textureTransform = *(Transform*)data.parameters[15].value;
    Transform::Transpose(textureTransform, textureTransform);
    GXLoadTexMtxImm(textureTransform.m, GX_TEXMTX0, GX_MTX3x4);
    TARExtension::SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_TEX0, GX_TEXMTX0, 0, GX_PTIDENTITY);
    if (data.textureDirty[1])
        ((TARExtension*)((unsigned char*)data.parameters[11].value+4))->Use(GX_TEXMAP1, 1);
    textureTransform = *(Transform*)data.parameters[16].value;
    Transform::Transpose(textureTransform, textureTransform);
    GXLoadTexMtxImm(textureTransform.m, GX_TEXMTX1, GX_MTX3x4);
    TARExtension::SetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX3x4, GX_TG_TEX1, GX_TEXMTX1, 0, GX_PTIDENTITY);
    CheckAddress(data.displayList, "ASSERT - Display List address is out of bounds\n");
    DrawPrimitive(data, state);
}

static void CompBlock004Moh3_Cpt_Falloff_Texture2(PCodeData& data, StaticData& state) {
    state.state = (GeoPrimState*)data.parameters[9].value;
    float fog = ((float*)data.parameters[13].value)[0];
    bool fogEnabled;
    ContextExtension(Device::Get()->GetCurrentRenderContext())->GetFogEnable(fogEnabled);
    if (fog==1.0f && !fogEnabled)
        ContextExtension(Device::Get()->GetCurrentRenderContext())->SetFogEnable(true);
    else if (fog==0.0f && fogEnabled)
        ContextExtension(Device::Get()->GetCurrentRenderContext())->SetFogEnable(false);
    TARExtension::SetNumTexGens(2);
    TevStage::SetNumActiveStages(5);
    TevStage* stages = TevStages::gTevStages;
    stages[1].SetColourOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVREG0);
    stages[1].SetColourIn(GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
    stages[1].SetAlphaOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVREG0);
    stages[1].SetAlphaIn(GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
    stages[2].SetTextureMapAndUVs(GX_TEX_DISABLE, GX_TEXCOORD_NULL);
    stages[2].SetColourSource(GX_COLOR_NULL);
    stages[2].SetColourOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    stages[2].SetColourIn(GX_CC_CPREV, GX_CC_C0, GX_CC_A0, GX_CC_ZERO);
    stages[2].SetAlphaOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    stages[2].SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
    stages[3].SetTextureMapAndUVs(GX_TEX_DISABLE, GX_TEXCOORD_NULL);
    stages[3].SetColourSource(GX_COLOR1A1);
    stages[3].SetColourOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    stages[3].SetColourIn(GX_CC_CPREV, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
    stages[3].SetAlphaOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    stages[3].SetAlphaIn(GX_CA_ZERO, GX_CA_APREV, GX_CA_RASA, GX_CA_ZERO);
    stages[4].SetTextureMapAndUVs(GX_TEX_DISABLE, GX_TEXCOORD_NULL);
    stages[4].SetColourSource(GX_COLOR1A1);
    stages[4].SetColourOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    stages[4].SetColourIn(GX_CC_CPREV, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
    stages[4].SetAlphaOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    stages[4].SetAlphaIn(GX_CA_ZERO, GX_CA_APREV, GX_CA_RASA, GX_CA_ZERO);
    Transform view = *(Transform*)data.parameters[2].value;
    Transform transform;
    transform.BuildIdentity();
    float* position = (float*)data.parameters[12].value;
    transform.AppendTranslate(position[0], position[1], position[2]);
    transform.PostMult(view);
    Transform::Transpose(transform, transform);
    GXLoadPosMtxImm(transform.m, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    Transform normal = *(Transform*)data.parameters[1].value;
    Transform::Transpose(normal, normal);
    GXLoadNrmMtxImm(normal.m, GX_PNMTX0);
    if (state.vertexColours) {
        GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, 0, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
    } else {
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    }
    {
    GXSetNumChans(2);
    GXSetChanMatColor(GX_COLOR1A1, WhiteColour());
    GXColor zero = {0};
    GXSetChanAmbColor(GX_COLOR1A1, zero);
    GXLightObj light;
    GXColor white;
    white.r = 255;white.g = 255;white.b = 255;white.a = 255;
    GXInitLightColor(&light, white);
    GXInitLightPos(&light, 0.0f, 0.0f, 0.0f);
    GXLoadLightObjImm(&light, GX_LIGHT7);
    GXSetChanCtrl(GX_COLOR1, 0, GX_SRC_REG, GX_SRC_REG, GX_LIGHT7, GX_DF_CLAMP, GX_AF_NONE);
    GXSetChanCtrl(GX_ALPHA1, 1, GX_SRC_REG, GX_SRC_REG, GX_LIGHT7, GX_DF_CLAMP, GX_AF_NONE);
    }
    TevStage::SetPS2StyleOverBright(true, false);
    ((GeoPrimStateExtension*)state.state)->Use();
    if (!state.preserveVertexFormat) GeoPrimStateExtension::SetCurrentVertex(state.vertexFormat, 3);
    if (data.textureDirty[0]) ((TAR*)data.parameters[10].value)->Use();
    Transform textureTransform = *(Transform*)data.parameters[15].value;
    Transform::Transpose(textureTransform, textureTransform);
    GXLoadTexMtxImm(textureTransform.m, GX_TEXMTX0, GX_MTX3x4);
    TARExtension::SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_TEX0, GX_TEXMTX0, 0, GX_PTIDENTITY);
    if (data.textureDirty[1])
        ((TARExtension*)((unsigned char*)data.parameters[11].value+4))->Use(GX_TEXMAP1, 1);
    textureTransform = *(Transform*)data.parameters[16].value;
    Transform::Transpose(textureTransform, textureTransform);
    GXLoadTexMtxImm(textureTransform.m, GX_TEXMTX1, GX_MTX3x4);
    TARExtension::SetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX3x4, GX_TG_TEX1, GX_TEXMTX1, 0, GX_PTIDENTITY);
    CheckAddress(data.displayList, "ASSERT - Display List address is out of bounds\n");
    DrawPrimitive(data, state);
}

int GeoPrim_Moh3_Cpt_Falloff_Texture2::gNumVolatiles = 0;
// Without an initializer these are common symbols, which the original linker placed.
unsigned int GeoPrim_Moh3_Cpt_Falloff_Texture2::gIdentifier;
void* GeoPrim_Moh3_Cpt_Falloff_Texture2::gLastVolatileSource;
void* GeoPrim_Moh3_Cpt_Falloff_Texture2::gVolatileData;
int GeoPrim_Moh3_Cpt_Falloff_Texture2::gNoUploadsConstantSize;
int GeoPrim_Moh3_Cpt_Falloff_Texture2::gNoUploadsVariableSize;
unsigned char GeoPrim_Moh3_Cpt_Falloff_Texture2::gDefaultPCode[2] = {0, 0};

static inline void EmptyBlock(PCodeData&, StaticData&) {}

static void RenderMoh3_Cpt_Falloff_Texture2(GeoPrim* primitive) {
    static StaticData staticdata = {0};
    PCodeData data;
    data.identifier = &GeoPrim_Moh3_Cpt_Falloff_Texture2::gIdentifier;
    data.defaultPCode = GeoPrim_Moh3_Cpt_Falloff_Texture2::gDefaultPCode;
    data.numVolatiles = GeoPrim_Moh3_Cpt_Falloff_Texture2::gNumVolatiles;
    data.lastVolatileSource = &GeoPrim_Moh3_Cpt_Falloff_Texture2::gLastVolatileSource;
    data.volatileData = &GeoPrim_Moh3_Cpt_Falloff_Texture2::gVolatileData;
    data.noUploadsConstantSize = &GeoPrim_Moh3_Cpt_Falloff_Texture2::gNoUploadsConstantSize;
    data.noUploadsVariableSize = &GeoPrim_Moh3_Cpt_Falloff_Texture2::gNoUploadsVariableSize;
    ProcessPCode(data, primitive, 17);
    if (data.resetState) {
        GXColor white = {255};
        white.g = 255;white.b = 255;white.a = 255;
        GXSetChanAmbColor(GX_COLOR0A0, white);
        GXSetChanMatColor(GX_COLOR0A0, white);
        TevStage::ResetToDefault();
        TARExtension::ResetTexCoordGens();
    }
    if (data.formatDirty || data.positionIndex8!=staticdata.positionIndex8 || data.colourIndex8!=staticdata.colourIndex8 || data.normalIndex8!=staticdata.normalIndex8 || data.textureIndex8[0]!=staticdata.textureIndex8[0] || data.textureIndex8[1]!=staticdata.textureIndex8[1]) {
        data.fastDisplayList = false;
        GXClearVtxDesc();
        staticdata.positionIndex8 = data.positionIndex8;
        if (data.positionIndex8) GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
        else GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
        staticdata.colourIndex8 = data.colourIndex8;
        if (data.colourIndex8) GXSetVtxDesc(GX_VA_CLR0, GX_INDEX8);
        else GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
        staticdata.normalIndex8 = data.normalIndex8;
        if (data.normalIndex8) GXSetVtxDesc(GX_VA_NRM, GX_INDEX8);
        else GXSetVtxDesc(GX_VA_NRM, GX_INDEX16);
        staticdata.textureIndex8[0] = data.textureIndex8[0];
        if (data.textureIndex8[0]) GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
        else GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
        staticdata.textureIndex8[1] = data.textureIndex8[1];
        if (data.textureIndex8[1]) GXSetVtxDesc(GX_VA_TEX1, GX_INDEX8);
        else GXSetVtxDesc(GX_VA_TEX1, GX_INDEX16);
    }
    if (data.formatDirty) {
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_POS, GX_POS_XYZ, GX_U16, 8);
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_NRM, GX_NRM_XYZ, GX_S8, 6);
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_TEX0, GX_TEX_ST, GX_S16, 10);
        TARExtension::SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, 0, GX_PTIDENTITY);
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_TEX1, GX_TEX_ST, GX_S16, 10);
        TARExtension::SetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_IDENTITY, 0, GX_PTIDENTITY);
        TARExtension::SetNumTexGens(2);
        GXSetNumChans(1);
        staticdata.attributesPerVertex = 5;
        staticdata.vertexFormat = 0xd600;
        staticdata.preserveVertexFormat = 1;
        GeoPrimStateExtension::SetCurrentVertex(0xd600, -1);
        staticdata.vertexColours = 1;
    }
    CheckAddress(data.parameters[4].value, "ASSERT - Coordinate address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_POS, data.parameters[4].value, 6);
    CheckAddress(data.parameters[5].value, "ASSERT - Colour address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_CLR0, data.parameters[5].value, 4);
    CheckAddress(data.parameters[6].value, "ASSERT - Normal address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_NRM, data.parameters[6].value, 3);
    CheckAddress(data.parameters[7].value, "ASSERT - Texture0 UV address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_TEX0, data.parameters[7].value, 4);
    CheckAddress(data.parameters[8].value, "ASSERT - Texture1 UV address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_TEX1, data.parameters[8].value, 4);
    switch(data.block) {
    case 0: EmptyBlock(data, staticdata);break;
    case 1: EmptyBlock(data, staticdata);break;
    case 2: EmptyBlock(data, staticdata);break;
    case 5: break;
    case 3: CompBlock003Moh3_Cpt_Falloff_Texture2(data, staticdata);break;
    case 4: CompBlock004Moh3_Cpt_Falloff_Texture2(data, staticdata);break;
    }
    if (data.variationCode) {
        while (data.variationCode[0]==2) {
            data.parameters[data.variationCode[1]].value = (char*)data.parameters[data.variationCode[1]].value - *(int*)(data.variationCode+2)*CurrentVariation;
            data.variationCode+=6;
        }
    }
}

RenderMethod rm_Moh3_Cpt_Falloff_Texture2(RenderMoh3_Cpt_Falloff_Texture2, Moh3_Cpt_Falloff_Texture2_FieldNames, Moh3_Cpt_Falloff_Texture2_FieldSizes, "Moh3_Cpt_Falloff_Texture2");
