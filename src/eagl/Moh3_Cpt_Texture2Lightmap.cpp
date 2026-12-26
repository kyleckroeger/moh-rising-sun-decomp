// AI-assisted reconstruction from GR8E69; see docs/Rendering.md.
#include "EAGLRenderMethod.h"
#include "EAGLPointLighting.h"
using namespace EAGL;
using namespace EAGLInternal;

extern RenderMethod rm_Moh3_Cpt_Texture2Lightmap;

// One slot per field below, after "Parameters" in the base class. The constructor is not called in this
// file; the variable names it registers are in the file's string pool, in the order of their slots.
class GeoPrim_Moh3_Cpt_Texture2Lightmap : public GeoPrim {
  public:
    ParameterSlot modelViewMatrix, viewMatrix, lights, coordinates, colours, normals, uv, uv1, uv2, state, texture, texture1, texture2, offset, renderFlags, activeLights, matAnim0, matAnim1, matAnim2, computationIndex;
    static int gNumVolatiles;
    static unsigned char gDefaultPCode[2];
    static unsigned int gIdentifier;
    static void* gLastVolatileSource;
    static void* gVolatileData;
    static int gNoUploadsConstantSize;
    static int gNoUploadsVariableSize;
    GeoPrim_Moh3_Cpt_Texture2Lightmap() {
        method = &rm_Moh3_Cpt_Texture2Lightmap;
        pcode = 0;
        bool found;
        modelViewMatrix.value = DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpModelViewMatrix", found);
        viewMatrix.value = DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpViewMatrix", found);
        lights.value = DynamicLoader::GetRegisteredVar("Compartment::Lights", found);
    }
};

static char* Moh3_Cpt_Texture2Lightmap_FieldNames[] = {
    "Parameters", "MVMatrix", "ViewMatrix", "Lights", "Coordinates", "Colours", "Normals", "UV",
    "UV1", "UV2", "State", "GeomName_Texture", "GeomName_Texture1", "GeomName_Texture2", "Offset",
    "RenderFlags", "GeomName_ActiveLights", "GeomName_MatAnim0", "GeomName_MatAnim1",
    "GeomName_MatAnim2", "GeomName_ComputationIndex", 0
};
static int Moh3_Cpt_Texture2Lightmap_FieldSizes[] = {16, 64, 64, 16, 6, 4, 3, 4, 4, 4, 60, 88, 88, 88, 16, 16, 16, 64, 64, 64, 4};

static void CompBlock003Moh3_Cpt_Texture2Lightmap(PCodeData& data, StaticData& state) {
    state.state = (GeoPrimState*)data.parameters[10].value;
    float fog = ((float*)data.parameters[15].value)[0];
    bool fogEnabled;
    ContextExtension(Device::Get()->GetCurrentRenderContext())->GetFogEnable(fogEnabled);
    if (fog==1.0f && !fogEnabled)
        ContextExtension(Device::Get()->GetCurrentRenderContext())->SetFogEnable(true);
    else if (fog==0.0f && fogEnabled)
        ContextExtension(Device::Get()->GetCurrentRenderContext())->SetFogEnable(false);
    if ((int)((float*)data.parameters[15].value)[2] == 6) {
        TARExtension::SetNumTexGens(3);
        TevStage::SetNumActiveStages(4);
        TevStage* stages = TevStages::gTevStages;
        stages[0].SetColourSource(GX_COLOR_NULL);
        stages[0].SetColourOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        stages[0].SetColourIn(GX_CC_ZERO, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO);
        stages[0].SetAlphaOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        stages[0].SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
        stages[1].SetTextureMapAndUVs(GX_TEXMAP2, GX_TEXCOORD2);
        stages[1].SetColourSource(GX_COLOR_NULL);
        stages[1].SetColourOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVREG0);
        stages[1].SetColourIn(GX_CC_ZERO, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO);
        stages[1].SetAlphaOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVREG0);
        stages[1].SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
        stages[2].SetTextureMapAndUVs(GX_TEXMAP1, GX_TEXCOORD1);
        stages[2].SetColourSource(GX_COLOR_NULL);
        stages[2].SetColourOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        stages[2].SetColourIn(GX_CC_CPREV, GX_CC_C0, GX_CC_TEXA, GX_CC_ZERO);
        stages[2].SetAlphaOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        stages[2].SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
        stages[3].SetTextureMapAndUVs(GX_TEX_DISABLE, GX_TEXCOORD_NULL);
        stages[3].SetColourSource(GX_COLOR0A0);
        stages[3].SetColourIn(GX_CC_ZERO, GX_CC_RASC, GX_CC_CPREV, GX_CC_ZERO);
        stages[3].SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
    } else {
        TARExtension::SetNumTexGens(3);
        TevStage::SetNumActiveStages(4);
        TevStage* stages = TevStages::gTevStages;
        stages[0].SetColourSource(GX_COLOR_NULL);
        stages[0].SetColourIn(GX_CC_ZERO, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO);
        stages[0].SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
        stages[1].SetColourSource(GX_COLOR_NULL);
        stages[1].SetColourIn(GX_CC_CPREV, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO);
        stages[1].SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        stages[2].SetColourSource(GX_COLOR_NULL);
        stages[2].SetColourIn(GX_CC_CPREV, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO);
        stages[2].SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        stages[3].SetTextureMapAndUVs(GX_TEX_DISABLE, GX_TEXCOORD_NULL);
        stages[3].SetColourSource(GX_COLOR0A0);
        stages[3].SetColourIn(GX_CC_ZERO, GX_CC_RASC, GX_CC_CPREV, GX_CC_ZERO);
        stages[3].SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
    }
    Transform view = *(Transform*)data.parameters[2].value;
    Transform transform;
    transform.BuildIdentity();
    float* position = (float*)data.parameters[14].value;
    transform.AppendTranslate(position[0], position[1], position[2]);
    transform.PostMult(view);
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
    TevStage::SetPS2StyleOverBright(true, false);
    ((GeoPrimStateExtension*)state.state)->Use();
    if (!state.preserveVertexFormat) GeoPrimStateExtension::SetCurrentVertex(state.vertexFormat, 3);
    if (data.textureDirty[0]) ((TAR*)data.parameters[11].value)->Use();
    Transform textureTransform = *(Transform*)data.parameters[17].value;
    Transform::Transpose(textureTransform, textureTransform);
    GXLoadTexMtxImm(textureTransform.m, GX_TEXMTX0, GX_MTX3x4);
    TARExtension::SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_TEX0, GX_TEXMTX0, 0, GX_PTIDENTITY);
    if (data.textureDirty[1])
        ((TARExtension*)((unsigned char*)data.parameters[12].value+4))->Use(GX_TEXMAP1, 1);
    textureTransform = *(Transform*)data.parameters[18].value;
    Transform::Transpose(textureTransform, textureTransform);
    GXLoadTexMtxImm(textureTransform.m, GX_TEXMTX1, GX_MTX3x4);
    TARExtension::SetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX3x4, GX_TG_TEX1, GX_TEXMTX1, 0, GX_PTIDENTITY);
    if (data.textureDirty[2])
        ((TARExtension*)((unsigned char*)data.parameters[13].value+4))->Use(GX_TEXMAP2, 2);
    textureTransform = *(Transform*)data.parameters[19].value;
    Transform::Transpose(textureTransform, textureTransform);
    GXLoadTexMtxImm(textureTransform.m, GX_TEXMTX2, GX_MTX3x4);
    TARExtension::SetTexCoordGen(GX_TEXCOORD2, GX_TG_MTX3x4, GX_TG_TEX2, GX_TEXMTX2, 0, GX_PTIDENTITY);
    CheckAddress(data.displayList, "ASSERT - Display List address is out of bounds\n");
    DrawPrimitive(data, state);
}

static void CompBlock004Moh3_Cpt_Texture2Lightmap(PCodeData& data, StaticData& state) {
    state.state = (GeoPrimState*)data.parameters[10].value;
    float fog = ((float*)data.parameters[15].value)[0];
    bool fogEnabled;
    ContextExtension(Device::Get()->GetCurrentRenderContext())->GetFogEnable(fogEnabled);
    if (fog==1.0f && !fogEnabled)
        ContextExtension(Device::Get()->GetCurrentRenderContext())->SetFogEnable(true);
    else if (fog==0.0f && fogEnabled)
        ContextExtension(Device::Get()->GetCurrentRenderContext())->SetFogEnable(false);
    if ((int)((float*)data.parameters[15].value)[2] == 6) {
        TARExtension::SetNumTexGens(3);
        TevStage::SetNumActiveStages(4);
        TevStage* stages = TevStages::gTevStages;
        stages[0].SetColourSource(GX_COLOR_NULL);
        stages[0].SetColourOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        stages[0].SetColourIn(GX_CC_ZERO, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO);
        stages[0].SetAlphaOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        stages[0].SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
        stages[1].SetTextureMapAndUVs(GX_TEXMAP2, GX_TEXCOORD2);
        stages[1].SetColourSource(GX_COLOR_NULL);
        stages[1].SetColourOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVREG0);
        stages[1].SetColourIn(GX_CC_ZERO, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO);
        stages[1].SetAlphaOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVREG0);
        stages[1].SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
        stages[2].SetTextureMapAndUVs(GX_TEXMAP1, GX_TEXCOORD1);
        stages[2].SetColourSource(GX_COLOR_NULL);
        stages[2].SetColourOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        stages[2].SetColourIn(GX_CC_CPREV, GX_CC_C0, GX_CC_TEXA, GX_CC_ZERO);
        stages[2].SetAlphaOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        stages[2].SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
        stages[3].SetTextureMapAndUVs(GX_TEX_DISABLE, GX_TEXCOORD_NULL);
        stages[3].SetColourSource(GX_COLOR0A0);
        stages[3].SetColourIn(GX_CC_ZERO, GX_CC_RASC, GX_CC_CPREV, GX_CC_ZERO);
        stages[3].SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
    } else {
        TARExtension::SetNumTexGens(3);
        TevStage::SetNumActiveStages(4);
        TevStage* stages = TevStages::gTevStages;
        stages[0].SetColourSource(GX_COLOR_NULL);
        stages[0].SetColourIn(GX_CC_ZERO, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO);
        stages[0].SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
        stages[1].SetColourSource(GX_COLOR_NULL);
        stages[1].SetColourIn(GX_CC_CPREV, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO);
        stages[1].SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        stages[2].SetColourSource(GX_COLOR_NULL);
        stages[2].SetColourIn(GX_CC_CPREV, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO);
        stages[2].SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        stages[3].SetTextureMapAndUVs(GX_TEX_DISABLE, GX_TEXCOORD_NULL);
        stages[3].SetColourSource(GX_COLOR0A0);
        stages[3].SetColourIn(GX_CC_ZERO, GX_CC_RASC, GX_CC_CPREV, GX_CC_ZERO);
        stages[3].SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
    }
    Transform view = *(Transform*)data.parameters[2].value;
    Transform transform;
    transform.BuildIdentity();
    float* position = (float*)data.parameters[14].value;
    transform.AppendTranslate(position[0], position[1], position[2]);
    transform.PostMult(view);
    Transform::Transpose(transform, transform);
    GXLoadPosMtxImm(transform.m, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    Transform normal = *(Transform*)data.parameters[1].value;
    Transform::Transpose(normal, normal);
    GXLoadNrmMtxImm(normal.m, GX_PNMTX0);
    PointLight *lights = (PointLight *)data.parameters[3].value;
    int *indices = (int *)data.parameters[16].value;
    Transform lightView = *(Transform *)data.parameters[2].value;
    EAGL_SET_POINT_LIGHTS(lights, indices, lightView)
    TevStage::SetPS2StyleOverBright(true, false);
    ((GeoPrimStateExtension*)state.state)->Use();
    if (!state.preserveVertexFormat) GeoPrimStateExtension::SetCurrentVertex(state.vertexFormat, 3);
    if (data.textureDirty[0]) ((TAR*)data.parameters[11].value)->Use();
    Transform textureTransform = *(Transform*)data.parameters[17].value;
    Transform::Transpose(textureTransform, textureTransform);
    GXLoadTexMtxImm(textureTransform.m, GX_TEXMTX0, GX_MTX3x4);
    TARExtension::SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_TEX0, GX_TEXMTX0, 0, GX_PTIDENTITY);
    if (data.textureDirty[1])
        ((TARExtension*)((unsigned char*)data.parameters[12].value+4))->Use(GX_TEXMAP1, 1);
    textureTransform = *(Transform*)data.parameters[18].value;
    Transform::Transpose(textureTransform, textureTransform);
    GXLoadTexMtxImm(textureTransform.m, GX_TEXMTX1, GX_MTX3x4);
    TARExtension::SetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX3x4, GX_TG_TEX1, GX_TEXMTX1, 0, GX_PTIDENTITY);
    if (data.textureDirty[2])
        ((TARExtension*)((unsigned char*)data.parameters[13].value+4))->Use(GX_TEXMAP2, 2);
    textureTransform = *(Transform*)data.parameters[19].value;
    Transform::Transpose(textureTransform, textureTransform);
    GXLoadTexMtxImm(textureTransform.m, GX_TEXMTX2, GX_MTX3x4);
    TARExtension::SetTexCoordGen(GX_TEXCOORD2, GX_TG_MTX3x4, GX_TG_TEX2, GX_TEXMTX2, 0, GX_PTIDENTITY);
    CheckAddress(data.displayList, "ASSERT - Display List address is out of bounds\n");
    DrawPrimitive(data, state);
}

int GeoPrim_Moh3_Cpt_Texture2Lightmap::gNumVolatiles = 0;
// Without an initializer these are common symbols, which the original linker placed.
unsigned int GeoPrim_Moh3_Cpt_Texture2Lightmap::gIdentifier;
void* GeoPrim_Moh3_Cpt_Texture2Lightmap::gLastVolatileSource;
void* GeoPrim_Moh3_Cpt_Texture2Lightmap::gVolatileData;
int GeoPrim_Moh3_Cpt_Texture2Lightmap::gNoUploadsConstantSize;
int GeoPrim_Moh3_Cpt_Texture2Lightmap::gNoUploadsVariableSize;
unsigned char GeoPrim_Moh3_Cpt_Texture2Lightmap::gDefaultPCode[2] = {0, 0};

static inline void EmptyBlock(PCodeData&, StaticData&) {}

static void RenderMoh3_Cpt_Texture2Lightmap(GeoPrim* primitive) {
    static StaticData staticdata = {0};
    PCodeData data;
    data.identifier = &GeoPrim_Moh3_Cpt_Texture2Lightmap::gIdentifier;
    data.defaultPCode = GeoPrim_Moh3_Cpt_Texture2Lightmap::gDefaultPCode;
    data.numVolatiles = GeoPrim_Moh3_Cpt_Texture2Lightmap::gNumVolatiles;
    data.lastVolatileSource = &GeoPrim_Moh3_Cpt_Texture2Lightmap::gLastVolatileSource;
    data.volatileData = &GeoPrim_Moh3_Cpt_Texture2Lightmap::gVolatileData;
    data.noUploadsConstantSize = &GeoPrim_Moh3_Cpt_Texture2Lightmap::gNoUploadsConstantSize;
    data.noUploadsVariableSize = &GeoPrim_Moh3_Cpt_Texture2Lightmap::gNoUploadsVariableSize;
    ProcessPCode(data, primitive, 20);
    if (data.resetState) {
        GXColor white = {255};
        white.g = 255;white.b = 255;white.a = 255;
        GXSetChanAmbColor(GX_COLOR0A0, white);
        GXSetChanMatColor(GX_COLOR0A0, white);
        TevStage::ResetToDefault();
        TARExtension::ResetTexCoordGens();
    }
    if (data.formatDirty || data.positionIndex8!=staticdata.positionIndex8 || data.colourIndex8!=staticdata.colourIndex8 || data.normalIndex8!=staticdata.normalIndex8 || data.textureIndex8[0]!=staticdata.textureIndex8[0] || data.textureIndex8[1]!=staticdata.textureIndex8[1] || data.textureIndex8[2]!=staticdata.textureIndex8[2]) {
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
        staticdata.textureIndex8[2] = data.textureIndex8[2];
        if (data.textureIndex8[2]) GXSetVtxDesc(GX_VA_TEX2, GX_INDEX8);
        else GXSetVtxDesc(GX_VA_TEX2, GX_INDEX16);
    }
    if (data.formatDirty) {
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_POS, GX_POS_XYZ, GX_U16, 8);
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_NRM, GX_NRM_XYZ, GX_S8, 6);
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_TEX0, GX_TEX_ST, GX_S16, 10);
        TARExtension::SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, 0, GX_PTIDENTITY);
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_TEX1, GX_TEX_ST, GX_S16, 10);
        TARExtension::SetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_IDENTITY, 0, GX_PTIDENTITY);
        GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_TEX2, GX_TEX_ST, GX_S16, 10);
        TARExtension::SetTexCoordGen(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX2, GX_IDENTITY, 0, GX_PTIDENTITY);
        TARExtension::SetNumTexGens(3);
        GXSetNumChans(1);
        staticdata.attributesPerVertex = 6;
        staticdata.vertexFormat = 0x1d600;
        staticdata.preserveVertexFormat = 1;
        GeoPrimStateExtension::SetCurrentVertex(0x1d600, -1);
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
    CheckAddress(data.parameters[9].value, "ASSERT - Texture2 UV address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_TEX2, data.parameters[9].value, 4);
    switch(data.block) {
    case 0: EmptyBlock(data, staticdata);break;
    case 1: EmptyBlock(data, staticdata);break;
    case 2: EmptyBlock(data, staticdata);break;
    case 5: break;
    case 3: CompBlock003Moh3_Cpt_Texture2Lightmap(data, staticdata);break;
    case 4: CompBlock004Moh3_Cpt_Texture2Lightmap(data, staticdata);break;
    }
    if (data.variationCode) {
        while (data.variationCode[0]==2) {
            data.parameters[data.variationCode[1]].value = (char*)data.parameters[data.variationCode[1]].value - *(int*)(data.variationCode+2)*CurrentVariation;
            data.variationCode+=6;
        }
    }
}

RenderMethod rm_Moh3_Cpt_Texture2Lightmap(RenderMoh3_Cpt_Texture2Lightmap, Moh3_Cpt_Texture2Lightmap_FieldNames, Moh3_Cpt_Texture2Lightmap_FieldSizes, "Moh3_Cpt_Texture2Lightmap");
