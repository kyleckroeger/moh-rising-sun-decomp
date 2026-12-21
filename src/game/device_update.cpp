// AI-assisted partial reconstruction from GR8E69. See docs/research/gameplay-linking.md.
#if defined(DECOMP_COMPARE)
#include "Shell.h"
#include "GCPADStatus.h"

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
    int mask = pad->buttons;
    buttons = mask;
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
    input[15] = (int)((sx + 1.0f) * 127.0f);
    input[16] = (int)((1.0f - sy) * 127.0f);
    input[17] = (int)((x + 1.0f) * 127.0f);
    input[18] = (int)((1.0f - y) * 127.0f);
    input[6] = z * 255;
    input[7] = a * 255;
    input[8] = b * 255;
    input[9] = xButton * 255;
    input[10] = yButton * 255;
    input[11] = up * 255;
    input[12] = down * 255;
    input[13] = left * 255;
    input[14] = right * 255;
    int analog = input[15];
    input[21] = 128 + ((input[1] - input[0]) >> 1);
    if (input[21] == 128)
        input[21] = 128 + ((analog - 128) >> 1);
    input[20] = 128 + (down - up) * 127;
    input[19] = 128 + (right - left) * 127;
    input[22] = 128 + (input[0] >> 1);
    input[23] = 128 + (input[1] >> 1);
}
#endif
