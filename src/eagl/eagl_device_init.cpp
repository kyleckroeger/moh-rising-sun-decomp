// AI-assisted GR8E69 reconstruction. See docs/research/device-and-queue.md.
#include "EAGLDraw.h"
#include "StaticInitialization.h"
#include "VerbosityControlInit.h"
#include <dolphin/base/PPCArch.h>

namespace EAGL {
Device::~Device() {
    while (privateData.contexts)
        RemoveRenderContext(privateData.contexts);

    EAGLInternal::DevicePrivate::gpCurrentRenderContext = 0;
    EAGLInternal::DevicePrivate::gpCurrentTextureRenderContext = 0;
    DynamicLoader::gConsPool.RemoveType("EAGL::TAR");
    DynamicLoader::gConsPool.RemoveType("Model");
    DynamicLoader::gRuntimeAllocConsPool.RemoveType("EAGL::TAR");
    DynamicLoader::gRuntimeAllocConsPool.RemoveType("EAGL::GeoPrimState");
    DynamicLoader::UnRegisterVar("EAGL::ViewPort::gpProjectionMatrix");
    DynamicLoader::UnRegisterVar("EAGL::ViewPort::gpViewMatrix");
    DynamicLoader::UnRegisterVar("EAGL::ViewPort::gpModelMatrix");
    DynamicLoader::UnRegisterVar("EAGL::ViewPort::gpModelViewMatrix");
    DynamicLoader::UnRegisterVar("EAGL::ViewPort::gpViewProjectionMatrix");
    DynamicLoader::UnRegisterVar("EAGL::ViewPort::gpModelViewProjectionMatrix");
    DynamicLoader::gSymbolPool.FreeMemory();
    DynamicLoader::gRuntimeAllocConsPool.FreeMemory();
    DynamicLoader::gConsPool.FreeMemory();

    for (RenderMethod *method = EAGLInternal::gpRenderMethodList; method; method = method->next)
        DynamicLoader::UnRegisterVar(method->name);
}
} // namespace EAGL

extern VerbosityControlView deviceExtension __asm__("_Q24EAGL15DeviceExtension.sVerbosityControl");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        deviceExtension.initialize(3);
    }
}

EAGL::Device::Device() : extension(this) {
    EAGLInternal::DevicePrivate::gpCurrentDevice = this;
}

// The hardware fast-cast sequence uses r3 as its scratch register.
// See docs/research/device-and-queue.md for the SDK and GR8E69 evidence.
static inline void InitFastCast() {
    enum { CastU8 = 4, CastU16 = 5, CastS8 = 6, CastS16 = 7 };
#define INIT_FAST_CAST_PAIR(gqr, format) \
    __asm__ volatile ("li 3,%0\n\t" \
                      "oris 3,3,%0\n\t" \
                      "mtspr %1,3" : : "i"(format), "i"(gqr) : "r3")
    INIT_FAST_CAST_PAIR(GQR2, CastU8);
    INIT_FAST_CAST_PAIR(GQR3, CastU16);
    INIT_FAST_CAST_PAIR(GQR4, CastS8);
    INIT_FAST_CAST_PAIR(GQR5, CastS16);
#undef INIT_FAST_CAST_PAIR
}

namespace EAGLInternal {
void TARConstructor(void *, EAGL::DynamicLoader *, const char *);
void TARDestructor(void *);
void ModelConstructor(void *, EAGL::DynamicLoader *, const char *);
void ModelDestructor(void *);
void *RuntimeAllocGeoPrimStateConstructor(const char *, EAGL::DynamicLoader *, int &, bool &, const char *);
void RuntimeAllocGeoPrimStateDestructor(void *, int);
void *RuntimeAllocTARConstructor(const char *, EAGL::DynamicLoader *, int &, bool &, const char *);
void RuntimeAllocTARDestructor(void *, int);
}

namespace EAGL {
void SymbolInit();

int Device::Init() {
    using namespace EAGLInternal;
    privateData.initialized = 1;
    InitFastCast();
    SymbolInit();
    RenderMethod *method = gpRenderMethodList;
    DevicePrivate::gpCurrentDevice = this;

    DynamicLoader::gConsPool.AddType("EAGL::TAR", TARConstructor, TARDestructor);
    DynamicLoader::gConsPool.AddType("Model", ModelConstructor, ModelDestructor);
    DynamicLoader::gRuntimeAllocConsPool.AddType("EAGL::GeoPrimState", RuntimeAllocGeoPrimStateConstructor,
                                                RuntimeAllocGeoPrimStateDestructor);
    DynamicLoader::gRuntimeAllocConsPool.AddType("EAGL::TAR", RuntimeAllocTARConstructor,
                                                RuntimeAllocTARDestructor);
    for (; method; method = method->next)
        DynamicLoader::RegisterVar(method->name, method);
    return 1;
}
} // namespace EAGL
