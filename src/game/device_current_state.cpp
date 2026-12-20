// AI-assisted reconstruction from GR8E69. See docs/research/gameplay-linking.md.
#include "Shell.h"

extern int g_port_state_cur[4];

int CDeviceManager::GetCurrentState(unsigned char port) {
    if (port >= 4)
        return -1;
    return g_port_state_cur[port];
}
