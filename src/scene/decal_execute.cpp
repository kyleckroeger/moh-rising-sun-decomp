// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "DecalStorage.h"
#include "DrawContext.h"

using namespace EAGL;
using namespace EAGLInternal;

// GameCube write-gather pipe. See the particle and sprite drawing units.
union DecalPort {
    unsigned char byte;
    float real;
};
volatile DecalPort decalFifo __attribute__((address(0xcc008000)));
static inline void Position(float x, float y, float z) {
    decalFifo.real = x;
    decalFifo.real = y;
    decalFifo.real = z;
}
static inline void TexCoord(float u, float t) {
    decalFifo.real = u;
    decalFifo.real = t;
}
static inline void Point(const COORD3 &v, float u, float t) {
    Position(v.x, v.y, v.z);
    TexCoord(u, t);
}
void CDecalManager::ExecuteDraw(CDrawContext &, void **parameters) {
    CDecalManager *manager = (CDecalManager *)parameters[0];
    GeoPrimState *state = manager->renderer.GetState();
    state->SetCullEnable(false);

    CMatrix matrix;
    CMatrix *model = &matrix;
    if (!CMatrix::s_ClassInit) {
        CMatrix::InitClass();
    }
    model->GetSlot(0);
    gGlobalModelMatrix = *(const MATRIX4 *)model;
    Transform transform;
    transform.BuildMatrix(&gGlobalViewProjectionMatrix);
    transform.PrependMatrix(&gGlobalModelMatrix);
    gGlobalModelViewProjectionMatrix = *(MATRIX4 *)&transform;
    transform.BuildMatrix(&gGlobalViewMatrix);
    transform.PrependMatrix(&gGlobalModelMatrix);
    gGlobalModelViewMatrix = *(MATRIX4 *)&transform;
    transform = *(Transform *)&gGlobalModelViewMatrix;
    Transform::Transpose(transform, transform);
    GXLoadPosMtxImm(transform.m, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
    GXColor white = {255};
    white.g = 255;
    white.b = 255;
    white.a = 255;
    GXSetChanAmbColor(GX_COLOR0A0, white);
    GXSetChanMatColor(GX_COLOR0A0, white);
    TevStage::SetPS2StyleOverBright(false, false);
    bool fog;
    ContextExtension(Device::Get()->GetCurrentRenderContext())->GetFogEnable(fog);
    if (fog) {
        ContextExtension(Device::Get()->GetCurrentRenderContext())->SetFogEnable(false);
    }
    state->extension.Use();
    GeoPrimStateExtension::SetCurrentVertex(0x4200, 1);
    GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GeoPrimStateExtension::SetAttributeFormat(0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    TARExtension::SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, 0, GX_PTIDENTITY);
    TARExtension::SetNumTexGens(1);
    TevStage::ResetToDefault();
    TevStage::SetNumActiveStages(1);
    TevStage &stage = TevStages::gTevStages[0];
    stage.SetColourIn(GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    stage.SetAlphaIn(GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
    TevStage::SetHardware();

    for (DecalSet *set = manager->sets.begin(); set != manager->sets.end(); ++set) {
        if (set->decals.empty()) {
            continue;
        }
        set->texture->Use();
        TevStage::SetHardware();
        GXBegin(GX_QUADS, GX_VTXFMT0, set->decals.size() * 4);
        for (_STL::list<Decal>::const_iterator it = set->decals.begin(); it != set->decals.end(); ++it) {
            const Decal &decal = *it;
            Point(decal.vertices[0], 0.0f, 0.0f);
            Point(decal.vertices[2], 1.0f, 0.0f);
            Point(decal.vertices[3], 1.0f, 1.0f);
            Point(decal.vertices[1], 0.0f, 1.0f);
        }
    }
}
