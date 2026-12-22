// Codex-assisted adaptation from Frontline src/game/quaternion.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#include "CQuaternion.h"

extern "C" float sqrtf(float);

// The matrix as a two-dimensional array member; element addresses show the original indexed it this way.
struct MatrixElements {
    float m[4][4];
};

void CQuaternion::SetFromMatrix(const CMatrix &matrix) {
    const MatrixElements &e = reinterpret_cast<const MatrixElements &>(matrix);
    float scale;
    float trace = e.m[0][0] + e.m[1][1] + e.m[2][2];
    if (!(trace <= 0.0f)) {
        scale = sqrtf(trace + 1.0f);
        w = scale * 0.5f;
        scale = 0.5f / scale;
        x = (e.m[2][1] - e.m[1][2]) * scale;
        y = (e.m[0][2] - e.m[2][0]) * scale;
        z = (e.m[1][0] - e.m[0][1]) * scale;
    } else {
        static const int next[3] = {1, 2, 0};
        int i = e.m[1][1] > e.m[0][0];
        if (!(e.m[2][2] <= e.m[i][i]))
            i = 2;
        int j = next[i];
        int k = next[j];
        scale = sqrtf(e.m[i][i] - e.m[j][j] - e.m[k][k] + 1.0f);
        float *component[3] = {&x, &y, &z};
        *component[i] = scale * 0.5f;
        scale = 0.5f / scale;
        *component[j] = (e.m[j][i] + e.m[i][j]) * scale;
        *component[k] = (e.m[k][i] + e.m[i][k]) * scale;
        w = (e.m[k][j] - e.m[j][k]) * scale;
    }
    Normalize();
}
