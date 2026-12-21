// AI-assisted GR8E69 reconstruction. See docs/research/device-and-queue.md.
#ifdef DECOMP_COMPARE
// Include the three preceding exact fragments for their shared string pool.
// Only the Init symbol below is measured by this comparison.
#include "../../src/eagl/eagl_device_dtor.cpp"
#include "../../src/startup/startup_device.cpp"
#include "../../src/eagl/eagl_device_ctor.cpp"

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
    // GR8E69 sets GQR2 through GQR5 for fast casts here. The comparison
    // omits these four hardware writes and cannot initialize a live device.
    SymbolInit();
    DevicePrivate::gpCurrentDevice = this;

    RenderMethod *method = gpRenderMethodList;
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
#endif
