// AI-assisted GR8E69 reconstruction. See docs/research/frontline-review.md.
#include "Shell.h"

// Private port tracking shared with the controller update code.
extern int g_port_state_prev[4];
extern int g_port_state_cur[4];
extern signed char g_port_last_known_good;

CDeviceManager::CDeviceManager() {
    numDevices = 0;
    stateChanged = 1;
    field23bc = field23b8 = 0;
    for (int i = 0; i < 4; i++)
        g_port_state_prev[i] = g_port_state_cur[i] = 0;
    g_port_last_known_good = -1;
}
