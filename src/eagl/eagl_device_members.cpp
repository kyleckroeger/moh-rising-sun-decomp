// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "EAGLDraw.h"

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
}
