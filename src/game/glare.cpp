// AI-assisted reconstruction from GR8E69 glare.cpp: light glares, their pool and the level's glare resources. Names come from
// the symbol table; member names are inferred from the code. The draw callback does nothing. See docs/Rendering.md.
#include "profile.h"
#include <map>
#include "CRC.h"
#include "DwiContainers.h"
#include "GlareManager.h"
#include "EAGLMaterial.h"
#include "EAGLViewPort.h"

CGlareManager g_manager;

CGlare::CGlare(CGlareResource &source) : drawEnabled(1), resource(&source) {}
CGlare::~CGlare() {}

void CGlare::InitClass() { g_manager.Init(); }

void CGlare::ResetClass() { g_manager.Reset(); }

void CGlare::ShutdownClass() { g_manager.Shutdown(); }

CGlare *CGlare::Create(int id, bool add) {
    CGlare *glare = g_manager.Create(id);
    if (add && glare)
        g_scene.Add(*glare, 0);
    return glare;
}

void CGlare::Draw(CDrawContext &context) {
    DrawCommand command;
    command.parameters[0] = this;
    command.execute = CGlareManager::ExecuteDraw;
    context.AddCommand((ERenderBins)10, command);
}

// The call site clears the CR1 argument bit before the original memset call.
extern "C" void *clearPosition(void *, int, unsigned int, ...) __asm__("memset");

static inline void Copy(COORD3 &out, const CVector3 &position) {
    out.x = position.x;
    out.y = position.y;
    out.z = position.z;
}

int CGlare::IsVisible(CDrawContext &) const {
    EAGL::ViewPort *view = EAGL::Device::Get()->GetCurrentRenderContext()->GetCurrentViewPort();
    COORD3 center;
    COORD3 point;
    clearPosition(&point, 0, sizeof(point));
    Copy(point, position);
    center = point;
    return view->IsSphereInView(center, resource->resource->records->sphereRadius->real);
}

// The pool's allocation is tagged with this line of the original's header.
inline void GlarePool::Init(int size) {
    capacity = size;
    storage = (CGlare *)DWI_alloc("source/system/freepool.h:38", size * sizeof(CGlare), 1024);
    active = 0;
    free = storage;
    count = 0;
    LinkFree();
}

CGlareManager::CGlareManager() : enabled(0), unknown04(1), resourceCount(0), resources(0) {}

void CGlareManager::Init() {
    enabled = 1;
    LevelFileContentsStruct_ *r = TLT_FindNextResourceByType((TLTResourceID)15, 0);
    while (r) {
        resourceCount++;
        r = TLT_FindNextResourceByType((TLTResourceID)16, r);
    }
    if (resourceCount) {
        resources = new CGlareResource[resourceCount];
        r = TLT_FindNextResourceByType((TLTResourceID)15, 0);
        int i = 0;
        while (r) {
            resources[i++].Init(r);
            r = TLT_FindNextResourceByType((TLTResourceID)16, r);
        }
        pool.Init(64);
    }
}

void CGlareManager::Reset() { pool.Reset(); }

void CGlareManager::Shutdown() {
    pool.Shutdown();
    if (resources)
        delete resources;
    resources = 0;
    enabled = 0;
}

CGlare *CGlareManager::Create(int id) {
    CGlareResource *resource = Find(id);
    if (!resource)
        return 0;
    CGlare *glare = pool.Alloc();
    if (glare)
        glare = new (glare) CGlare(*resource);
    return glare;
}

CGlareResource *CGlareManager::Find(int id) {
    CGlareResource *found = 0;
    for (int i = 0; i < resourceCount; i++) {
        if (id == resources[i].GetId()) {
            found = &resources[i];
            break;
        }
    }
    return found;
}

CGlareResource::CGlareResource() { resource = 0; }

void CGlareResource::Init(LevelFileContentsStruct_ *file) {
    resource = (CGlareLevelResource *)file;
    // ProDG uses a separate zero for the fade and cone checks. The local
    // register name reproduces the fade operand without extending its lifetime.
    register float fadeZero __asm__("fr11") = 0.0f;
    float near = resource->records->fadeStart->real;
    float far = resource->records->fadeEnd->real;
    if (near != fadeZero || far != fadeZero) {
        if (!(near >= fadeZero)) {
            resource->records->fadeStart->real = __builtin_fabsf(near);
        }
        // Compare against the original signed distance even after correcting the stored value.
        if (!(far > near) && near != fadeZero) {
            resource->records->fadeEnd->real = __builtin_fabsf(near) + 1.0f;
        }
    }

    float inner = resource->records->coneInner->real;
    float outer = resource->records->coneOuter->real;
    if (inner != 0.0f || outer != 0.0f) {
        if (inner < 0.0f || !(inner < 90.0f)) {
            inner = resource->records->coneInner->real = 0.0f;
        }
        if (!(outer > inner)) {
            outer = resource->records->coneOuter->real = inner + 30.0f;
        }
        resource->records->coneInner->real = cosf(inner * 0.017453294f);
        resource->records->coneOuter->real = cosf(outer * 0.017453294f);
    }

    int size;
    bool result;
    char *data = (char *)TLT_LoadFromRepository(resource->records->texture->text, &size, &result);
    tar.SwapShape((const SHAPE *)(data + ((int *)data)[5]));
    tar.SetClampMode((EAGL::ClampMode)0);
}

void CGlareManager::ExecuteDraw(CDrawContext &, void **) {}
