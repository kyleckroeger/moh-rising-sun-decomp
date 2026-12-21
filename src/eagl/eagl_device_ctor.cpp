// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "EAGLDraw.h"

EAGL::Device::Device() : extension(this) {
    EAGLInternal::DevicePrivate::gpCurrentDevice = this;
}
