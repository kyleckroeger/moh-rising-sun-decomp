// AI-assisted GR8E69 reconstruction of decal.cpp. See docs/Rendering.md.
#include "profile.h"
#include <list>
#include <vector>
#include "EAGLGCBuffer.h"
#include "EAGLDraw.h"
#include "EAGLDrawObject.h"
#include "DwiContainers.h"
#include "CRC.h"
#include "DecalStorage.h"
#include "CDBObject.h"
#include "CMatrix.h"
#include "CollisionProjection.h"
#include "CollisionVector.h"
#include "DrawContext.h"
#include "Toilet.h"
#include "Volume.h"

void DebugMsg(const char *, ...);
float MathFunRandomRealSigned(float, float);
float MathFunRandomReal(float, float);

static inline unsigned int PackColour(unsigned char r, unsigned char g, unsigned char b, unsigned char a) {
    return r << 24 | g << 16 | b << 8 | a;
}

static CDecalManager *g_pSingleton = 0;
// Set at startup and read by nothing that survives. The value is proven; the packing function is a guess.
static unsigned int g_COLOR = PackColour(128, 128, 128, 128);


DecalSet::DecalSet(_STL::allocator<Decal> &allocator) : decals(allocator), texture(0), resource(0) {
}
DecalSet::DecalSet(const DecalSet &other) : decals(other.decals), texture(other.texture), resource(other.resource) {
}

CDecalManager *CDecalManager::GetSingleton() {
    if (!g_pSingleton) {
        g_pSingleton = new ("source/gfx/decal.cpp:98") CDecalManager;
        g_pSingleton->Init();
    }
    return g_pSingleton;
}
void CDecalManager::ResetSingleton() {
    if (g_pSingleton) {
        delete g_pSingleton;
        g_pSingleton = 0;
    }
}

CDecalManager::CDecalManager() {
    decalCount = 0;
}
CDecalManager::~CDecalManager() {
    for (DecalSet *set = sets.begin(); set != sets.end(); ++set) {
        delete set->texture;
    }
}

void CDecalManager::Init() {
    renderer.Init();
    EAGL::GeoPrimState *state = renderer.GetState();
    state->SetTransparencyMethod(EAGL::TM_ALPHA);
    state->SetAlphaBlendMode(EAGL::ABM_BLEND);
    state->SetDepthTestMethod(EAGL::DTM_LEQUAL);
    state->SetAlphaCompareValue(0);
    state->SetAlphaTestMethod(EAGL::ATM_GREATER);
    state->extension.SetZWritesEnable(false);

    for (LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)34, 0); resource;
         resource = TLT_FindNextResourceByType((TLTResourceID)34, resource)) {
        const char *name = (const char *)resource->data[1]->value;
        char *file = (char *)TLT_LoadFileFromLevelBigFile(name, 0);
        resource->data[6]->scalar *= 0.017453294f;
        sets.push_back(DecalSet(allocator));
        DecalSet &set = sets.back();
        if (file) {
            const SHAPE *shape = (const SHAPE *)(file + ((int *)file)[5]);
            set.texture = new ("source/gfx/decal.cpp:183") EAGL::TAR(shape);
            set.texture->SetClampMode((EAGL::ClampMode)0);
        } else {
            DebugMsg("WARNING: Cannot find decal texture \"%s\".\n", name);
            set.texture = 0;
        }
        set.resource = resource;
    }
    g_scene.Add(*this, 0);
}

void CDecalManager::ClearDecals() {
    CDecalManager *manager = GetSingleton();
    for (DecalSet *set = manager->sets.begin(); set != manager->sets.end(); set++)
        set->decals.clear();
    manager->decalCount = 0;
}
void CDecalManager::Reset() {
    ClearDecals();
    g_scene.Add(*GetSingleton(), 0);
}
struct DecalSurface {
    unsigned char unknown_0[12];
    short side;
    unsigned short surfaceType;
};
void CDecalManager::AddBulletDecal(const CCollision &collision, bool flag) {
    const SClsnContact *contact = collision.contacts;
    if (contact) {
        DecalSurface *surface = (DecalSurface *)contact->feature;
        unsigned int crc = 0;
        if (surface)
            crc = CSurfaceType::GetDecalCRC(surface->surfaceType, surface->side >= 0);
        CDecalManager *manager = GetSingleton();
        Decal *decal = manager->AcquireDecal(crc);
        if (decal)
            manager->InitDecalFromCollision(*decal, contact, flag);
    }
}

// This call site uses the variadic convention for the original memset.
extern "C" void *clearDecal(void *, int, unsigned int, ...) __asm__("memset");

Decal *CDecalManager::AcquireDecal(int crc) {
    Decal *decal = 0;
    DecalSet *set;
    for (set = sets.begin(); set != sets.end(); ++set) {
        if (set->resource->data[0]->value == crc) {
            break;
        }
    }
    if (set != sets.end()) {
        if (decalCount == 256) {
            DecalSet *candidate = sets.begin();
            DecalSet *end = sets.end();
            DecalSet *largest = candidate;
            for (; candidate != end; ++candidate) {
                if (largest->decals.size() < candidate->decals.size()) {
                    largest = candidate;
                }
            }
            largest->decals.pop_front();
            --decalCount;
        }
        Decal fresh;
        clearDecal(&fresh, 0, sizeof(fresh));
        set->decals.push_back(fresh);
        decal = &set->decals.back();
        decal->fade = -1.0f;
        decal->set = set;
        ++decalCount;
    }
    return decal;
}

// Helper names are inferred.
static inline void Negate(CVector3 &v) {
    v.x = -v.x;
    v.y = -v.y;
    v.z = -v.z;
}
static inline void SetCoord(COORD3 &v, float x, float y, float z) {
    v.x = x;
    v.y = y;
    v.z = z;
}

void CDecalManager::InitDecalFromCollision(Decal &decal, const SClsnContact *contact, bool reverse) {
    TLTResourceEntry **data = decal.set->resource->data;
    float width = data[2]->scalar;
    float height = data[3]->scalar;
    float minimum = data[4]->scalar;
    float maximum = data[5]->scalar;
    float angle = data[6]->scalar;
    if (!(width > 0.0f)) {
        width = 1.0f;
    }
    if (!(height > 0.0f)) {
        height = 1.0f;
    }
    if (!(minimum > 0.0f)) {
        minimum = 1.0f;
    }
    if (!(maximum > 0.0f)) {
        maximum = 1.0f;
    }

    CVector3 normal(contact->normal);
    if (reverse) {
        Negate(normal);
    }
    CVector3 right, front;
    if (!((float)fabs(Component(normal, 2)) >= (float)fabs(Component(normal, 0)))) {
        CVector3 axis(0, 0, -1);
        CrossProduct(front, normal, axis);
        CrossProduct(right, front, normal);
    } else {
        CVector3 axis(-1, 0, 0);
        CrossProduct(front, normal, axis);
        CrossProduct(right, front, normal);
    }

    CMatrix frame, spin;
    frame.SetRight(right);
    frame.SetFront(front);
    frame.SetUp(normal);
    frame.SetPos(contact->position);
    spin.BuildRotZ(MathFunRandomRealSigned(-angle, angle));
    CMatrix::s_TempMat = frame;
    frame.Multiply(spin, CMatrix::s_TempMat);

    // The stored corners follow the original strip layout. Submission uses 0, 2, 3, 1.
    float scale = MathFunRandomReal(minimum, maximum);
    float w = width * scale;
    float h = height * scale;
    SetCoord(decal.vertices[0], -w, h, 0.005f);
    SetCoord(decal.vertices[2], w, h, 0.005f);
    SetCoord(decal.vertices[3], w, -h, 0.005f);
    SetCoord(decal.vertices[1], -w, -h, 0.005f);
    CVector3 in, out;
    in.Set(decal.vertices[0].x, decal.vertices[0].y, decal.vertices[0].z);
    CollisionViewPoint(out, frame, in);
    SetCoord(decal.vertices[0], out.x, out.y, out.z);
    in.Set(decal.vertices[2].x, decal.vertices[2].y, decal.vertices[2].z);
    CollisionViewPoint(out, frame, in);
    SetCoord(decal.vertices[2], out.x, out.y, out.z);
    in.Set(decal.vertices[3].x, decal.vertices[3].y, decal.vertices[3].z);
    CollisionViewPoint(out, frame, in);
    SetCoord(decal.vertices[3], out.x, out.y, out.z);
    in.Set(decal.vertices[1].x, decal.vertices[1].y, decal.vertices[1].z);
    CollisionViewPoint(out, frame, in);
    SetCoord(decal.vertices[1], out.x, out.y, out.z);
}

int CDecalManager::IsVisible(CDrawContext &) const { return 1; }
unsigned int CDecalManager::IsDrawEnabled() const { return 1; }
void CDecalManager::Draw(CDrawContext &context) {
    DrawCommand command;
    command.parameters[0] = this;
    command.execute = ExecuteDraw;
    context.AddCommand((ERenderBins)7, command);
}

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
    model->Ident();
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

void CDecalManager::BeginUpdate(float) {}
