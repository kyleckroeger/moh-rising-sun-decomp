// AI-assisted reconstruction from GR8E69 devicemgr.cpp: the controllers' state, rumble and ports. Class and method names
// come from the symbol table. See docs/research/gameplay-linking.md.
#include <string.h>
#include "Shell.h"
#include "GCPADStatus.h"
#include "PauseMenu.h"
#include "Screen.h"

extern "C" {
int PAD_active(int pad);
void PAD_update();
void PADControlMotor(int pad, unsigned int command);
}
extern CInputEvent masterEventTable[181];

unsigned char CGcDevice::MAX_NUM_PORTS = 4;
static int g_port_state_prev[4];
static int g_port_state_cur[4];
static signed char g_port_last_known_good;

int CGcDevice::Reset() {
    buttons = 0;
    memset(input, 0, sizeof(input));
    memcpy(events, masterEventTable, sizeof(events));
    field8e4 = 0;
    field8dc = 0.0f;
    field8e0 = 0.0f;
    field8e8 = 0.0f;
    return 1;
}

void ClampStickSquare(GCPADStatus *pad, float &x, float &y, float limit) {
    x = pad->stickX;
    if (!(x <= limit))
        x = limit;
    else if (!(x >= -limit))
        x = -limit;
    y = pad->stickY;
    if (y > limit)
        y = limit;
    else if (!(y >= -limit))
        y = -limit;
}

void ClampSubstickSquare(GCPADStatus *pad, float &x, float &y, float limit) {
    x = pad->substickX;
    if (!(x <= limit))
        x = limit;
    else if (!(x >= -limit))
        x = -limit;
    y = pad->substickY;
    if (y > limit)
        y = limit;
    else if (!(y >= -limit))
        y = -limit;
}

void CGcDevice::Update() {
    if (port == -1)
        return;
    GCPADStatus *pad = PAD_getdataptr(port);
    float x, y, sx, sy;
    ClampStickSquare(pad, x, y, 44.0f);
    ClampSubstickSquare(pad, sx, sy, 34.0f);
    x *= 1.0f / 44.0f;
    y *= 1.0f / 44.0f;
    sx *= 1.0f / 34.0f;
    sy *= 1.0f / 34.0f;
    buttons = pad->buttons;
    int mask = buttons;
    int up = ((mask >> 3) & 1);
    int down = ((mask >> 2) & 1);
    int left = (mask & 1);
    int right = ((mask >> 1) & 1);
    int z = ((mask >> 4) & 1);
    int xButton = ((mask >> 10) & 1);
    int yButton = ((mask >> 11) & 1);
    int a = ((mask >> 8) & 1);
    int b = ((mask >> 9) & 1);
    input[0] = pad->left;
    input[1] = pad->right;
    input[2] = (int)sx;
    input[3] = (int)sy;
    input[4] = (int)x;
    input[5] = (int)y;
    int rx = (int)((sx + 1.0f) * 127.0f);
    int ry = (int)((1.0f - sy) * 127.0f);
    int lx = (int)((x + 1.0f) * 127.0f);
    int ly = (int)((1.0f - y) * 127.0f);
    unsigned char analog = rx;
    input[15] = rx;
    input[16] = ry;
    input[17] = lx;
    input[18] = ly;
    input[6] = z * 255;
    input[7] = a * 255;
    input[8] = b * 255;
    input[9] = xButton * 255;
    input[10] = yButton * 255;
    input[11] = up * 255;
    input[12] = down * 255;
    input[13] = left * 255;
    input[14] = right * 255;
    input[21] = 128 + ((input[1] - input[0]) >> 1);
    if (input[21] == 128) {
        int value = 128 + ((analog - 128) >> 1);
        input[21] = value;
    }
    input[20] = 128 + (down - up) * 127;
    input[19] = 128 + (right - left) * 127;
    input[22] = 128 + (input[0] >> 1);
    input[23] = 128 + (input[1] >> 1);
}

const void *CGcDevice::GetInputState() const {
    if (port == -1)
        return 0;
    if (PAD_active(port))
        return (const char *)this + 2;
    return 0;
}

CInputEvent *CGcDevice::GetEventTable() {
    if (port == -1)
        return 0;
    return (CInputEvent *)((char *)this + 0x60);
}

const CInputEvent *CGcDevice::GetEventTable() const {
    if (port == -1)
        return 0;
    return (const CInputEvent *)((const char *)this + 0x60);
}

int CGcDevice::SetActuatorFX(unsigned char effect, unsigned char channel, float magnitude, float duration) {
    switch ((int)effect) {
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        effect = 10;
        channel = 0;
        actuators[0].intensity = 177.0f;
        break;
    case 0:
        if (channel)
            return 0;
        actuators[channel].intensity = 0.0f;
        break;
    case 1:
    case 2:
        channel = 0;
        actuators[0].intensity = magnitude;
        break;
    case 9:
        channel = 0;
        actuators[0].intensity = 100.0f;
        break;
    case 10:
        channel = 0;
        actuators[0].intensity = 177.0f;
        break;
    case 11:
    case 12:
        channel = 0;
        actuators[0].intensity = 255.0f;
        break;
    case 13:
        if (channel)
            return 0;
        actuators[channel].intensity = (unsigned int)(magnitude * 255.0f);
        break;
    default:
        return 0;
    }
    actuators[channel].effect = effect;
    actuators[channel].duration = duration;
    actuators[channel].remaining = duration;
    actuators[channel].onTime = 0.0f;
    actuators[channel].offTime = 0.0f;
    actuators[channel].active = 1;
    return 0;
}

int CGcDevice::UpdateActuators(float ticks) {
    float dt = ticks * (1.0f / 60.0f);
    int change = 0;
    if (PAD_getdataptr(port)->error)
        return 0;
    // A short gap still counts toward the continuous motor time.
    const float maximum = 20.0f;
    const float cooldown = 5.0f;
    const float gap = 0.5f;
    if (!(field8dc <= maximum)) {
        field8e0 += dt;
        if (!(field8e0 <= cooldown)) {
            field8e4 = 0;
            field8dc = 0.0f;
            field8e0 = 0.0f;
            field8e8 = 0.0f;
        }
        return 0;
    }
    if (field8e4 && !actuators[0].running) {
        field8e8 += dt;
        if (!(field8e8 <= gap)) {
            field8e4 = 0;
            field8e8 = 0.0f;
        }
    } else {
        field8e8 = 0.0f;
    }
    if (actuators[0].running || field8e4) {
        field8dc += dt;
        if (field8dc > maximum) {
            PADControlMotor(port, 2);
            return 0;
        }
        field8e4 = 1;
    } else {
        field8dc = 0.0f;
    }
    if (g_PauseScreen.paused) {
        if (actuators[0].running) {
            actuators[0].running = 0;
            PADControlMotor(port, 2);
        }
        return 0;
    }
    if (!actuators[0].active)
        return 0;
    actuators[0].remaining -= dt;
    if (actuators[0].remaining + dt <= 0.0f || !actuators[0].effect) {
        actuators[0].active = 0;
        actuators[0].running = 0;
        change = 1;
    } else if (!(actuators[0].onTime <= 0.0f)) {
        actuators[0].onTime -= dt;
        if (!(actuators[0].onTime > 0.0f)) {
            actuators[0].onTime = 0.0f;
            if (!(actuators[0].offTime <= 0.0f)) {
                actuators[0].running = 0;
                change = 1;
            }
        }
    } else {
        actuators[0].offTime -= dt;
        if (!(actuators[0].offTime > 0.0f)) {
            float strength;
            switch (actuators[0].effect) {
            case 1: {
                float scale = actuators[0].intensity * 180.0f;
                unsigned int peak = 75 + (unsigned int)scale;
                strength = peak - (unsigned int)(scale * (actuators[0].remaining / actuators[0].duration));
                break;
            }
            case 2: {
                strength = 75 + (unsigned int)(actuators[0].intensity * 180.0f *
                                               (actuators[0].remaining / actuators[0].duration));
                break;
            }
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
                strength = actuators[0].intensity;
                break;
            default:
                strength = actuators[0].intensity;
                break;
            }
            if (!(strength <= 230.0f))
                strength = 255.0f;
            if (!(strength >= 25.0f))
                strength = 0.0f;
            actuators[0].onTime = strength * (0.1 / 255.0);
            actuators[0].offTime = 0.1 - actuators[0].onTime;
            actuators[0].running = 1;
            change = 1;
        }
    }
    if (change) {
        if (actuators[0].running == 1)
            PADControlMotor(port, 1);
        else if (!actuators[0].effect)
            PADControlMotor(port, 2);
        else
            PADControlMotor(port, 0);
    }
    return 0;
}

CDeviceManager::CDeviceManager() {
    numDevices = 0;
    stateChanged = 1;
    field23bc = field23b8 = 0;
    for (int i = 0; i < 4; i++)
        g_port_state_prev[i] = g_port_state_cur[i] = 0;
    g_port_last_known_good = -1;
}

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

void CDeviceManager::SetPort(unsigned char device, signed char port) {
    devices[device].SetPort(port);
    devices[device].Reset();
    devices[device].Update();
    int count = 0;
    while (count < 4 && devices[count].GetPort() != -1)
        ++count;
    numDevices = count;
}

unsigned char CDeviceManager::GetNumDevices() const {
    return numDevices;
}

int CDeviceManager::GetNumPorts() const {
    return CGcDevice::MAX_NUM_PORTS;
}

const void *CDeviceManager::GetDeviceState(unsigned char device) const {
    if (!IsActive(devices[device].GetPort()))
        return 0;
    return devices[device].GetInputState();
}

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

int CDeviceManager::IsActive(signed char port) const {
    // This signed comparison has no lower-bound check in GR8E69.
    if (port >= 4)
        return 0;
    return g_port_state_cur[port] == 2;
}

int CDeviceManager::GetPortNum(unsigned char device) const {
    return *(const unsigned char *)&devices[device];
}

int CDeviceManager::GetCurrentState(unsigned char port) {
    if (port >= 4)
        return -1;
    return g_port_state_cur[port];
}
