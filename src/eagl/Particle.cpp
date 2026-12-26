// AI-assisted reconstruction from GR8E69; see docs/Rendering.md.
#include "EAGLRenderMethod.h"
using namespace EAGL;
using namespace EAGLInternal;

extern RenderMethod rm_Particle;

// One slot per field below, after "Parameters" in the base class. The constructor is not called in this
// file; the variable names it registers are in the file's string pool, in the order of their slots.
class GeoPrim_Particle : public GeoPrim {
  public:
    ParameterSlot modelViewMatrix, viewMatrix, coordinates, normals, uv, texture, state;
    static int gNumVolatiles;
    static unsigned char gDefaultPCode[4];
    static unsigned int gIdentifier;
    static void* gLastVolatileSource;
    static void* gVolatileData;
    static int gNoUploadsConstantSize;
    static int gNoUploadsVariableSize;
    GeoPrim_Particle() {
        method = &rm_Particle;
        pcode = 0;
        bool found;
        modelViewMatrix.value = DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpModelViewMatrix", found);
        viewMatrix.value = DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpViewMatrix", found);
    }
};

static char* Particle_FieldNames[] = {
    "Parameters", "MVMatrix", "ViewMatrix", "Coordinates", "Normals", "UV", "Texture", "State", 0
};
static int Particle_FieldSizes[] = {16, 64, 64, 12, 6, 8, 88, 60};

static void CompBlock000Particle(PCodeData& data, StaticData& state) {
    if (data.resetState) {
        state.state = (GeoPrimState*)data.parameters[7].value;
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
        if (data.textureDirty[0]) ((TAR*)data.parameters[6].value)->Use();
        CheckAddress(data.displayList, "ASSERT - Display List address is out of bounds\n");
        DrawPrimitive(data, state);
    }

    // The other static members are uninitialized. The original linker stored them with the common symbols.
    int GeoPrim_Particle::gNumVolatiles = 0;
    unsigned char GeoPrim_Particle::gDefaultPCode[4] = {4, 0, 0, 0};

    static void RenderParticle(GeoPrim* primitive) {
        static StaticData staticdata = {0};
        PCodeData data;
        data.identifier = &GeoPrim_Particle::gIdentifier;
        data.defaultPCode = GeoPrim_Particle::gDefaultPCode;
        data.numVolatiles = GeoPrim_Particle::gNumVolatiles;
        data.lastVolatileSource = &GeoPrim_Particle::gLastVolatileSource;
        data.volatileData = &GeoPrim_Particle::gVolatileData;
        data.noUploadsConstantSize = &GeoPrim_Particle::gNoUploadsConstantSize;
        data.noUploadsVariableSize = &GeoPrim_Particle::gNoUploadsVariableSize;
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
            GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
            GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_NRM, GX_NRM_XYZ, GX_S16, 14);
            GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
            TARExtension::SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, 0, GX_PTIDENTITY);
            TARExtension::SetNumTexGens(1);
            GXSetNumChans(0);
            staticdata.vertexFormat = 0x4600;
            staticdata.attributesPerVertex = 3;
            staticdata.preserveVertexFormat = 1;
            GeoPrimStateExtension::SetCurrentVertex(0x4600, -1);
    }
    CheckAddress(data.parameters[3].value, "ASSERT - Coordinate address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_POS, data.parameters[3].value, 12);
    CheckAddress(data.parameters[4].value, "ASSERT - Normal address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_NRM, data.parameters[4].value, 6);
    CheckAddress(data.parameters[5].value, "ASSERT - Texture0 UV address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_TEX0, data.parameters[5].value, 8);
    CompBlock000Particle(data, staticdata);
    if (data.variationCode) {
        while (data.variationCode[0]==2) {
            data.parameters[data.variationCode[1]].value = (char*)data.parameters[data.variationCode[1]].value - *(int*)(data.variationCode+2)*CurrentVariation;
            data.variationCode+=6;
        }
    }
}

RenderMethod rm_Particle(RenderParticle, Particle_FieldNames, Particle_FieldSizes, "Particle");
