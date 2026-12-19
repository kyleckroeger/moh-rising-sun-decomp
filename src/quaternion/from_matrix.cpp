// Codex-assisted adaptation from Frontline src/game/quaternion.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#if defined(DECOMP_COMPARE)
#include "CQuaternion.h"

extern "C" float sqrtf(float);

void CQuaternion::SetFromMatrix(const CMatrix &matrix) {
    const float (*m)[4] = (const float (*)[4])matrix.row;
    float scale;
    float trace = m[0][0] + m[1][1] + m[2][2];
    if (!(trace <= 0.0f)) {
        scale = sqrtf(trace + 1.0f);
        w = scale * 0.5f;
        scale = 0.5f / scale;
        x = (m[2][1] - m[1][2]) * scale;
        y = (m[0][2] - m[2][0]) * scale;
        z = (m[1][0] - m[0][1]) * scale;
    } else {
        static const int next[3] = {1, 2, 0};
        int i = m[1][1] > m[0][0];
        if (!(m[2][2] <= m[i][i]))
            i = 2;
        int j = next[i];
        int k = next[j];
        scale = sqrtf(m[i][i] - m[j][j] - m[k][k] + 1.0f);
        float *component[3] = {&x, &y, &z};
        *component[i] = scale * 0.5f;
        scale = 0.5f / scale;
        *component[j] = (m[j][i] + m[i][j]) * scale;
        *component[k] = (m[k][i] + m[i][k]) * scale;
        w = (m[k][j] - m[j][k]) * scale;
    }
    Normalize();
}
#endif
