// EAGL's device.cpp for every platform: the device's list of render contexts, and the allocation overrides.
#include "EAGLMaterial.h"

using namespace EAGL;
using namespace EAGLInternal;

void *Device::gGameLink = 0;
VerbosityControl Device::sVerbosityControl(3);

RenderContext *Device::NewRenderContext() {
    RenderContext *context = new RenderContext(this);
    AddRenderContext(context);
    privateData.SetCurrentRenderContext(context);
    return context;
}

void Device::DeleteRenderContext(RenderContext *context) {
    RemoveRenderContext(context);
    if (DevicePrivate::gpCurrentRenderContext == context) {
        RenderContextBase *next = privateData.contexts;
        while (next && next->skipped)
            next = next->privateData->next;
        DevicePrivate::gpCurrentRenderContext = (RenderContext *)next;
    }
}

void Device::AddRenderContext(RenderContextBase *context) {
    context->privateData->next = privateData.contexts;
    privateData.contexts = context;
}

void Device::RemoveRenderContext(RenderContextBase *context) {
    RenderContextBase *previous = privateData.contexts;
    if (context == previous) {
        privateData.contexts = context->privateData->next;
        if (context)
            delete context;
    } else {
        while (previous && previous->privateData->next != context)
            previous = previous->privateData->next;
        RenderContextPrivateBase *link = previous->privateData;
        RenderContextBase *removed = link->next;
        link->next = removed->privateData->next;
        if (removed)
            delete removed;
    }
    if (DevicePrivate::gpCurrentContext == context)
        DevicePrivate::gpCurrentContext = 0;
}

RenderContext *Device::GetCurrentRenderContext() const {
    return DevicePrivate::gpCurrentRenderContext;
}

RenderContextBase *Device::GetCurrentContext() const {
    return DevicePrivate::gpCurrentContext;
}

void DevicePrivate::SetCurrentRenderContext(RenderContext *context) {
    gpCurrentRenderContext = context;
    gpCurrentContext = context;
}

void Device::SetNewOverride(void *(*function)(unsigned int, const char *)) {
    EAGLMalloc = function;
}

void Device::SetDeleteOverride(void (*function)(void *, unsigned int)) {
    EAGLFree = function;
}

Device *Device::Get() {
    return DevicePrivate::gpCurrentDevice;
}
