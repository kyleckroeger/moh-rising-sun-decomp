// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "Shell.h"

void CDeviceManager::UpdateActuators(float elapsed) {
    for (int i = 0; i < numDevices; i++)
        devices[i].UpdateActuators(elapsed);
}

int CDeviceManager::SetActuatorState(unsigned char device, unsigned char a, unsigned char b, float c, float d) {
    devices[device].SetActuatorFX(a, b, c, d);
    return 1;
}

CInputEvent *CDeviceManager::GetEventTable(unsigned char device) {
    return devices[device].GetEventTable();
}

const CInputEvent *CDeviceManager::GetEventTable(unsigned char device) const {
    return devices[device].GetEventTable();
}
