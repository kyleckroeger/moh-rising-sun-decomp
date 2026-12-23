// AI-assisted reconstruction from GR8E69; see docs/Rendering.md.
#include "EAGLMaterial.h"
#if defined(DECOMP_COMPARE)
#include "EAGLPointLighting.h"
#endif
using namespace EAGL;
using namespace EAGLInternal;
#if defined(DECOMP_COMPARE)
static void CompBlock004Moh3_Cpt_Texture2Lightmap(PCodeData& data, StaticData& state) {
#else
static void CompBlock003Moh3_Cpt_Texture2Lightmap(PCodeData& data, StaticData& state) {
#endif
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
#if defined(DECOMP_COMPARE)
    Transform normal = *(Transform*)data.parameters[1].value;
    Transform::Transpose(normal, normal);
    GXLoadNrmMtxImm(normal.m, GX_PNMTX0);
    PointLight *lights = (PointLight *)data.parameters[3].value;
    int *indices = (int *)data.parameters[16].value;
    Transform lightView = *(Transform *)data.parameters[2].value;
    EAGL_SET_POINT_LIGHTS(lights, indices, lightView)
#else
    if (state.vertexColours) {
        GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, 0, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
    } else {
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    }
#endif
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
    TevStage::SetHardware();
    if (!data.drawArrays) {
        CallList(data.displayList, data.displayListSize, data.fastDisplayList);
    } else {
        PrimitiveType primitive;
        state.state->GetPrimitiveType(primitive);
        int count = *(int*)data.parameters[0].value;
        if (gpDisplayList) {
            int batch = (gDisplayListSize-3)/state.attributesPerVertex;
            batch = batch/12*12;
            GeoPrimStateExtension::SetCurrentVertex(state.vertexFormat, 2);
            if (*(int*)gpDisplayList==-1) {
                *gpDisplayList = (unsigned char)primitive;
                *(unsigned short*)(gpDisplayList+1) = batch;
                unsigned char* dst = gpDisplayList+3;
                for (unsigned char i = 0;i<batch;++i)
                    for (int j = 0;j<state.attributesPerVertex;++j) *dst++=i;
                while (dst<gpDisplayList+gDisplayListSize) *dst++=0;
                DCStoreRange(gpDisplayList, gDisplayListSize);
            }
            int bytes = (batch*state.attributesPerVertex+34)/32*32;
            bool called = false;
            while (count>=batch) {
                if (called) {
                    CallList(gpDisplayList, bytes, true);
                } else {
                    GXCallDisplayList(gpDisplayList, bytes);
                    called = true;
                }
                int consumed = batch;
                if (primitive==PRIMITIVE_TRIANGLE_STRIP) consumed-=2;
                RenderMethod::IncrementArrays(consumed);
                count-=consumed;
            }
            GXBegin(GX_TRIANGLES, GX_VTXFMT0, 0);
            FIFO8 = (unsigned char)primitive;
            FIFO16 = count;
            unsigned int i;
            int j;
            if (state.attributesPerVertex==4) {
                for (i = 0;i<(unsigned)count;++i) FIFO32 = i|(i<<8)|(i<<16)|(i<<24);
            } else if (state.attributesPerVertex==3) {
                for (i = 0;i<(unsigned)count;++i) {FIFO16 = i|(i<<8);FIFO8 = i;}
            } else if (state.attributesPerVertex==2) {
                for (i = 0;i<(unsigned)count;++i) FIFO16 = i|(i<<8);
            } else if (state.attributesPerVertex==1) {
                for (i = 0;i<(unsigned)count;++i) FIFO8 = i;
            } else {
                for (i = 0;i<(unsigned)count;++i)
                    for (j = 0;j<state.attributesPerVertex;++j) FIFO8 = i;
            }
            count*=state.attributesPerVertex;
            count+=3;
            while (count&31) {FIFO8 = 0;++count;}
        } else {
            GXBegin(GX_TRIANGLES, GX_VTXFMT0, 0);
            FIFO8 = (unsigned char)primitive;
            FIFO16 = count;
            unsigned int i;
            int j;
            if (state.attributesPerVertex==4) {
                for (i = 0;i<(unsigned)count;++i) {FIFO32 = i|(i<<16);FIFO32 = i|(i<<16);}
            } else if (state.attributesPerVertex==3) {
                for (i = 0;i<(unsigned)count;++i) {FIFO32 = i|(i<<16);FIFO16 = i;}
            } else if (state.attributesPerVertex==2) {
                for (i = 0;i<(unsigned)count;++i) FIFO32 = i|(i<<16);
            } else if (state.attributesPerVertex==1) {
                for (i = 0;i<(unsigned)count;++i) FIFO16 = i;
            } else {
                for (i = 0;i<(unsigned)count;++i)
                    for (j = 0;j<state.attributesPerVertex;++j) FIFO16 = i;
            }
            count+=count;
            count*=state.attributesPerVertex;
            count+=3;
            while (count&31) {FIFO8 = 0;++count;}
        }
    }
}
