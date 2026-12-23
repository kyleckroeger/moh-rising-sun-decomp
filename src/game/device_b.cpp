// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "Shell.h"

unsigned char CDeviceManager::GetNumDevices() const {
    return numDevices;
}

int CDeviceManager::GetNumPorts() const {
    return CGcDevice::MAX_NUM_PORTS;
}

