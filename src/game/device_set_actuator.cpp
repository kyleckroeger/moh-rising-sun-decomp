// AI-assisted reconstruction from GR8E69. See docs/research/gameplay-linking.md.
#include "Shell.h"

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
