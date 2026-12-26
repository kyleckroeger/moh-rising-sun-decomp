// AI-assisted reconstruction from GR8E69 input.cpp: the input manager, which maps the controllers' state to input events.
// Names as in Shell.h. See docs/research/gameplay-linking.md.
#include "profile.h"
#include <map>
#include "FEngStandard.h"
#include "FEString.h"
#include "FESimpleImage.h"
#include "GameSettingsViews.h"
#include "Shell.h"
#include "ShellManager.h"

extern "C" int PAD_scan(int);
extern "C" float powf(float, float);
template <class T> T MathFunClamp(T, T, T);
float TurnRateToTurnRateMultiplier(float);

int g_bPadInput_RampFromZero = 1;
CInputManager g_inputMgr;

CInputManager::CInputManager() {
    for (int i = 0; i < 4; i++) {
        portKeymaps[i] = 0;
        controllers[i] = 0;
    }
    controllerChecksEnabled = 1;
    field2400 = -1;
    field2404 = 0;
    badControllerSet = 0;
    field2408 = -1;
    badControllerPort = -1;
}

void CInputManager::Init() { keymap = 0; }

struct DeviceInput {
    unsigned short buttons;
    unsigned char values[26];
};
// A key map is a table of 64 key and event pairs. The table view is inferred from Frontline.
struct KeymapTable {
    KEYMAP entries[64];
};
void CInputManager::Update(float dt) {
    CDeviceManager::Update();
    if (g_GameFlow.levelIsShell && g_GameFlow.unknown_0)
        CheckControllers(true);
    if (badControllerSet) {
        if (badControllerPort == -1) {
            if (GetNumDevices())
                badControllerSet = 0;
        } else if (GetCurrentState(badControllerPort) == 2) {
            badControllerSet = 0;
        }
    }
    // First controller port with a nonzero mapped event this frame.
    field2400 = -1;
    for (int i = 0; i < GetNumDevices(); ++i) {
        CInputEvent *table = GetEventTable(i);
        unsigned long j;
        const DeviceInput *state = (const DeviceInput *)GetDeviceState(i);
        if (table && !state) {
            for (j = 0; j < 181; ++j) {
                table[j].field04 = 0;
                table[j].value = 0;
            }
            continue;
        }
        for (j = 0; j < 181; ++j)
            table[j].value = 0;
        if (!IsReady(i)) {
            for (j = 0; j < 181; ++j) {
                table[j].field04 = 0;
                table[j].value = 0;
            }
            continue;
        }
        if (g_bInMultiplayerMode || g_bCoopMultiplayer)
            keymap = portKeymaps[i];
        if (!keymap)
            continue;
        for (int k = 0;; ++k) {
            unsigned long id = ((KeymapTable *)keymap)->entries[k].key;
            if (id == 0xffff)
                break;
            int code = ((KeymapTable *)keymap)->entries[k].event;
            if (code == 0xffff) {
                table[id].value = 0;
                continue;
            }
            int flags = table[id].flags;
            unsigned char raw;
            if (flags & 1)
                raw = state->values[code];
            else if (flags & 16)
                raw = (state->buttons & code) == code;
            else
                raw = (state->buttons & code) != 0;
            int value = raw;
            if (flags & 4)
                value -= 128;
            if (flags & 1) {
                int dead = table[id].deadZone;
                int limit = (flags & 4) ? 127 : 255;
                if (((KeymapTable *)keymap)->entries[k].event > 18)
                    value <<= 1;
                if (g_bPadInput_RampFromZero) {
                    if (value > 0) {
                        value = (value - dead) * limit / (limit - dead);
                        if (value < 0)
                            value = 0;
                    } else {
                        value = (value + dead) * limit / (limit - dead);
                        if (value > 0)
                            value = 0;
                    }
                } else if (__builtin_abs(value) < dead) {
                    value = 0;
                }
                if (flags & 4)
                    value = MathFunClamp(value, -127, 127);
                else
                    value = MathFunClamp(value, 0, 255);
            }
            if (flags & 8) {
                static int s_cubed = 0;
                if (s_cubed) {
                    if (flags & 4)
                        value = value * value * value / (127 * 127);
                    else
                        value = value * value * value / (255 * 255);
                } else {
                    int negative = value < 0;
                    if (flags & 4) {
                        SCoreGameSettings *settings = g_GameSettings.profile;
                        SControllerPrefs &prefs = settings->profiles[settings->profileIndex[i]].controllerPrefs;
                        float sensitivity = prefs.analogSensitivity;
                        float multiplier = TurnRateToTurnRateMultiplier(prefs.turnSpeed);
                        if (!(sensitivity >= 0.01f))
                            sensitivity = 0.01f;
                        if (negative)
                            value = -value;
                        float exponent = 3.0f - 2.0f * sensitivity;
                        float gain = 0.5f * (sensitivity * sensitivity) + 0.8725f;
                        value = (int)(powf(value * (1.0f / 127.0f), exponent) * (gain * 127.0f) * multiplier);
                    } else {
                        value = value * value / 255;
                    }
                    if (negative)
                        value = -value;
                }
            }
            if (flags & 2) {
                int previous = table[id].field04;
                table[id].field04 = value;
                value = value && !previous;
            }
            table[id].value = value;
            if (field2400 == -1 && value)
                field2400 = GetPortNum(i);
        }
    }
    UpdateActuators(dt);
}

void CInputManager::Shutdown() {}

void CInputManager::SetController(unsigned char device, signed char port) {
    controllers[device] = port;
    SetPort(device, port);
}

void CInputManager::SetKeymap(unsigned char player, KEYMAP *map) {
    if (g_bInMultiplayerMode || g_bCoopMultiplayer)
        portKeymaps[player] = map;
    else
        keymap = map;
}

int CInputManager::GetValue(unsigned char device, unsigned short id) const {
    const CInputEvent *table = GetEventTable(device);
    int value;
    if (!table)
        value = 0;
    else
        value = table[id].value;
    return value;
}

int CInputManager::GetInputAnyDevice() const {
    if (PAD_scan(0xffff))
        return 1;
    for (int i = 0; i < GetNumDevices(); i++) {
        const CInputEvent *events = GetEventTable(i);
        if (events) {
            if (events[129].value)
                return 1;
            if (events[130].value)
                return 1;
            if (events[131].value)
                return 1;
            if (events[132].value)
                return 1;
        }
    }
    return 0;
}

bool CInputManager::IsReady(signed char device) const {
    return GetDeviceState(device) != 0;
}

int CInputManager::IsActive(signed char device) const {
    return CDeviceManager::IsActive(device);
}

void CInputManager::SetFeedback(unsigned char player, unsigned char a, unsigned char b, float c, float d) {
    if (!blockVibrations[player] && !masterBlockVibrations[player])
        SetActuatorState(player, a, b, c, d);
}

void CInputManager::Reset() {
    for (int i = 0; i < GetNumDevices(); i++) {
        CInputEvent *table = GetEventTable(i);
        if (table) {
            for (int j = 0; j < 181; j++) {
                table->value = 0;
                table->field04 = 0;
                table++;
            }
        }
    }
}

void CInputManager::SetBlockVibrations(bool block, unsigned char player) {
    blockVibrations[player] = block;
}

void CInputManager::SetMasterBlockVibrations(bool block, unsigned char player) {
    masterBlockVibrations[player] = block;
    if (block) {
        SetActuatorState(player, 0, 0, 0.0f, 0.0f);
        SetActuatorState(player, 0, 1, 0.0f, 0.0f);
    }
}

int CInputManager::CheckControllers(bool changedOnly) {
    if (changedOnly && !stateChanged)
        return GetNumDevices();
    if (controllerChecksEnabled) {
        int count = 0;
        unsigned char ports = GetNumPorts();
        for (int i = 0; count < 4 && i < ports; ++i) {
            if (IsActive(i)) {
                SetController(count, i);
                ++count;
            }
        }
        for (int i = count; i < 4; ++i)
            SetController(i, -1);
        g_Shell.SetNumberJoyPads(GetNumDevices());
    }
    return GetNumDevices();
}

void CInputManager::SetSPLockedPort(unsigned char port) {
    SetController(0, port);
    for (int i = 1; i <= 3; i++)
        SetController(i, -1);
    g_Shell.SetNumberJoyPads(1);
}

int CInputManager::FindDeviceIDFromPortNum(unsigned char port) const {
    for (int i = 0; i < GetNumDevices(); i++) {
        if (GetPortNum(i) == port)
            return (signed char)i;
    }
    return -1;
}

void CInputManager::SetBadControllerPort(unsigned char port) {
    if (GetCurrentState(port) != 2) {
        badControllerPort = port;
        badControllerSet = 1;
    }
}
