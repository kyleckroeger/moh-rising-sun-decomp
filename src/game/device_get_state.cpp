// AI-assisted reconstruction from GR8E69. See docs/research/gameplay-linking.md.
#include "Shell.h"

const void *CDeviceManager::GetDeviceState(unsigned char device) const {
    if (!IsActive(devices[device].GetPort()))
        return 0;
    return devices[device].GetInputState();
}
