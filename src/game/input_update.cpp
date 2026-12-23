// AI-assisted reconstruction from GR8E69. See docs/research/gameplay-linking.md.
#include "Shell.h"
#include "GameSettingsViews.h"

extern int g_bPadInput_RampFromZero;
extern "C" float powf(float, float);
template <class T> T MathFunClamp(T, T, T);
float TurnRateToTurnRateMultiplier(float);

struct DeviceInput {
    unsigned short buttons;
    unsigned char values[26];
};

// The observed first float is at 0x802a1cfc, before the aligned pool.
static const float minimumSensitivity[] __attribute__((section(".rodata.sensitivity"), aligned(4))) = {0.01f};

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
                        if (!(sensitivity >= minimumSensitivity[0]))
                            sensitivity = minimumSensitivity[0];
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
