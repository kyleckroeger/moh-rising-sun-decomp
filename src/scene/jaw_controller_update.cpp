// AI-assisted GR8E69 reconstruction. See docs/research/animation-render-tails.md.
// Frontline jaw_controller.cpp (CC0) corroborates the phase order and 59.94 Hz conversion.
#include "SceneObjects.h"

extern "C" float sinf(float);

void CJawController::Update(float elapsed) {
    value = 0.0f;
    if (timer > 0.0f || cycleCount) {
        timer -= elapsed / 59.94f;
        if (delaying) {
            if (timer <= 0.0f)
                delaying = 0;
        } else if (timer <= 0.0f) {
            if (cyclesLeft) {
                --cyclesLeft;
                closeStart = holdTime;
                closeEnd = holdTime + riseTime;
                timer = closeEnd + fallTime;
            } else if (type == 4) {
                closeStart = 86400.0f;
                closeEnd = closeStart + 0.5f;
                timer = closeEnd + 0.5f;
                maxValue = 0.5f;
                cyclesLeft = cycleCount = 1;
            } else if (type == 1) {
                timer = 86400.0f;
                delaying = 1;
            } else {
                cyclesLeft = cycleCount;
                timer = startDelay;
                delaying = 1;
            }
        } else if (timer > closeStart && timer < closeEnd) {
            value = 1.0f - (timer - closeStart) / (closeEnd - closeStart);
        } else if (timer <= closeStart) {
            value = timer / closeStart;
        }
        value *= sinf(0.017453294f * (90.0f * value));
        value = minValue + value * (maxValue - minValue);
    }
}
