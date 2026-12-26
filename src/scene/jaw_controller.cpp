// AI-assisted reconstruction from GR8E69; see docs/SceneObjects.md. Original source file: jaw_controller.cpp. The class, its
// methods and EJawType are named by the symbols; member names are descriptive. Medal of Honor: Frontline's jaw controller
// (CC0) is a semantic reference and corroborates the phase order and the 59.94 Hz conversion in Update.
#include "JawController.h"

extern "C" float sinf(float);
unsigned int MathFunRandomUI32Raw();

CJawController::CJawController()
    : closeStart(0.0f), closeEnd(0.0f), riseTime(0.0f), holdTime(0.0f), fallTime(0.0f), cyclesLeft(0),
      cycleCount(0), minValue(0.0f), maxValue(0.0f), previousCode(-1), currentCode(0), timer(0.0f),
      value(0.0f), startDelay(0.0f), delaying(1), type(0) {
}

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

void CJawController::SetMotionType(EJawType newType) {
    type = newType;
    switch (type) {
    case 5:
        riseTime = 0.4f;
        holdTime = 1.0f;
        fallTime = 5.0f;
        minValue = 0.0f;
        maxValue = 1.0f;
        cycleCount = 10;
        previousCode = currentCode;
        currentCode = 6;
        cyclesLeft = cycleCount;
        timer = startDelay = 2.0f;
        delaying = 1;
        break;
    case 6:
        riseTime = 6.0f;
        holdTime = 8.0f;
        fallTime = 4.0f;
        minValue = 0.0f;
        maxValue = 0.4f;
        cycleCount = MathFunRandomUI32Raw() % 5 + 5;
        previousCode = currentCode;
        currentCode = 1;
        cyclesLeft = cycleCount;
        timer = startDelay = 2.0f;
        delaying = 1;
        break;
    case 2:
        riseTime = 0.6f;
        holdTime = 0.4f;
        fallTime = 0.2f;
        minValue = 0.1f;
        maxValue = 0.5f;
        cycleCount = MathFunRandomUI32Raw() % 10 + 5;
        previousCode = currentCode;
        currentCode = 1;
        cyclesLeft = cycleCount;
        timer = startDelay = 2.0f;
        delaying = 1;
        break;
    case 3:
        riseTime = 0.4f;
        holdTime = 0.4f;
        fallTime = 0.1f;
        minValue = 0.15f;
        maxValue = 0.5f;
        cycleCount = MathFunRandomUI32Raw() % 10 + 5;
        previousCode = currentCode;
        currentCode = 9;
        cyclesLeft = cycleCount;
        timer = startDelay = 1.0f;
        delaying = 1;
        break;
    case 7:
        riseTime = 0.4f;
        holdTime = 0.4f;
        fallTime = 0.1f;
        minValue = 0.15f;
        maxValue = 0.5f;
        cycleCount = 10;
        previousCode = currentCode;
        currentCode = 9;
        cyclesLeft = cycleCount;
        timer = startDelay = 0.1f;
        delaying = 1;
        break;
    case 4:
        riseTime = 0.2f;
        holdTime = 0.5f;
        fallTime = 0.0f;
        minValue = 0.2f;
        maxValue = 0.8f;
        cycleCount = 6;
        previousCode = currentCode;
        currentCode = 9;
        cyclesLeft = cycleCount;
        timer = startDelay = 1.5f;
        delaying = 1;
        break;
    case 1:
        riseTime = 0.15f;
        holdTime = 5.0f;
        fallTime = 0.0f;
        minValue = 0.0f;
        maxValue = 0.7f;
        cycleCount = 1;
        previousCode = currentCode;
        currentCode = 9;
        cyclesLeft = cycleCount;
        timer = startDelay = 0.0f;
        delaying = 1;
        break;
    default:
        riseTime = 0.0f;
        holdTime = 86400.0f;
        fallTime = 0.0f;
        minValue = 0.0f;
        maxValue = 0.0f;
        cycleCount = 1;
        previousCode = currentCode;
        currentCode = 9;
        cyclesLeft = cycleCount;
        timer = startDelay = 0.0f;
        delaying = 0;
        break;
    }
}
