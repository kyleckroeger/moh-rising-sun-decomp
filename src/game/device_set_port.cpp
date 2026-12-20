// AI-assisted reconstruction from GR8E69. See docs/research/gameplay-linking.md.
#include "Shell.h"

void CDeviceManager::SetPort(unsigned char device, signed char port) {
    devices[device].SetPort(port);
    devices[device].Reset();
    devices[device].Update();
    int count = 0;
    while (count < 4 && devices[count].GetPort() != -1)
        ++count;
    numDevices = count;
}
