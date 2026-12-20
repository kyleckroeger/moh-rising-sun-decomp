// AI-assisted reconstruction from GR8E69. See docs/research/gameplay-linking.md.
// Only the signed axis bytes are observed in these functions.
struct GCPADStatus {
    unsigned short buttons;
    signed char stickX, stickY;
    signed char substickX, substickY;
};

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
