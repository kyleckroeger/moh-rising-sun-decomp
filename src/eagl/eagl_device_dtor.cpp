// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "EAGLDraw.h"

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
