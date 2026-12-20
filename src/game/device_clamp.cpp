// AI-assisted reconstruction from GR8E69. See docs/research/gameplay-linking.md.
#include "GCPADStatus.h"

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
