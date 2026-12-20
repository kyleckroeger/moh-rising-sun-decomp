// AI-assisted reconstruction from GR8E69. See docs/research/gameplay-linking.md.
#include "Shell.h"

extern int g_port_state_cur[4];

int CDeviceManager::IsActive(signed char port) const {
    // This signed comparison has no lower-bound check in GR8E69.
    if (port >= 4)
        return 0;
    return g_port_state_cur[port] == 2;
}
