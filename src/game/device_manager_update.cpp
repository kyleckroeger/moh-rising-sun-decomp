// AI-assisted reconstruction from GR8E69. See docs/research/gameplay-linking.md.
#include "Shell.h"
#include "Screen.h"

extern int g_port_state_prev[4];
extern int g_port_state_cur[4];
extern signed char g_port_last_known_good;
extern "C" int PAD_active(int);
extern "C" void PAD_update();

void CDeviceManager::Update() {
    static int updateFrame = 0;
    for (int i = 0; i < 4; ++i) {
        g_port_state_prev[i] = g_port_state_cur[i];
        if (g_port_state_cur[i] == 2 && i <= 4)
            g_port_last_known_good = i;
    }
    for (int i = 0; i < 4; ++i) {
        if (PAD_active(i)) {
            if (!g_port_state_cur[i]) {
                devices[i].SetActuatorFX(0, 0, 0.0f, 0.0f);
                devices[i].SetActuatorFX(0, 1, 0.0f, 0.0f);
                devices[i].Reset();
            }
            g_port_state_cur[i] = 2;
        } else
            g_port_state_cur[i] = 0;
    }
    for (int i = 0; i < numDevices; ++i) {
        int port = devices[i].GetPort();
        devices[i].Update();
        // GR8E69 keeps this extended-port path even with the four-entry state table.
        if (!PAD_active(port))
            g_port_state_cur[port] = 0;
        else if (port > 3 && field23b8)
            g_port_state_cur[port] = 2;
        if (port > 3 && field23b8) {
            g_port_state_cur[0] = 0;
            g_port_state_cur[1] = 0;
            g_port_state_cur[2] = 0;
            g_port_state_cur[3] = 0;
        }
    }
    stateChanged = 0;
    int count = 0;
    int ports = GetNumPorts();
    if ((field23b8 || field23bc) && ports > 4)
        ports = 4;
    for (int i = 0; i < ports; ++i) {
        if (g_port_state_cur[i] == 2)
            ++count;
        if (g_port_state_prev[i] != g_port_state_cur[i])
            stateChanged = 1;
    }
    if (count != numDevices || !count)
        stateChanged = 1;
    int frame = CScreen::GetVSyncs();
    if (frame != updateFrame) {
        updateFrame = frame;
        PAD_update();
    }
}
