// AI-assisted reconstruction from GR8E69. See docs/research/gameplay-linking.md.
#include "Shell.h"
#include "GCPADStatus.h"
#include "PauseMenu.h"
extern "C" void PADControlMotor(int, unsigned int);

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
