// EAGL's device on the GameCube: starting and stopping the library. See docs/research/device-and-queue.md.
#include "EAGLDraw.h"
#include "EAGLDeprecated.h"
#include <dolphin/base/PPCArch.h>

namespace EAGLInternal {
EAGL::Device *DevicePrivate::gpCurrentDevice = 0;
EAGL::RenderContext *DevicePrivate::gpCurrentRenderContext = 0;
EAGL::RenderContext *DevicePrivate::gpCurrentTextureRenderContext = 0;
EAGL::RenderContextBase *DevicePrivate::gpCurrentContext = 0;
// This zero word stands here in the original. Nothing refers to it, and the symbol table has lost its name.
void *DevicePrivate::gpUnknown = 0;
EAGL::RenderMethod *gpRenderMethodList = 0;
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

// The original keeps this one with the initialized data, though its value is set at startup.
VerbosityControl DeviceExtension::sVerbosityControl __attribute__((section(".data"))) = 3;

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

Device::Device() : extension(this) {
    EAGLInternal::DevicePrivate::gpCurrentDevice = this;
}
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

using namespace EAGLInternal;

namespace EAGL {
int Device::Init() {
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
}

namespace EAGLInternal {
DevicePrivate::DevicePrivate() {
    contexts = 0;
    initialized = 0;
}
DevicePrivate::~DevicePrivate() {}
}

namespace EAGL {
DeviceExtension::DeviceExtension(Device *device) : owner(device) {}
DeviceExtension::~DeviceExtension() {}

// Stand-ins for two functions that the linker dropped. Their names and texts are in the string pool; the empty parameter
// lists are a guess, and what they did after the notice is lost.
void DeviceExtension::NewTextureRenderContext() {
    EAGL_DEPRECATED("DeviceExtension::NewTextureRenderContext", "4.09.00", "Device::NewTextureRenderContext");
}

void DeviceExtension::DeleteTextureRenderContext() {
    EAGL_DEPRECATED("DeviceExtension::DeleteTextureRenderContext", "4.09.00", "Device::DeleteTextureRenderContext");
}
}
