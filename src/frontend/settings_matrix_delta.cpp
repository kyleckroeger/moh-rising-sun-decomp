// AI-assisted reconstruction from GR8E69; see docs/research/frontend-popup-list.md.
#include "GameSettings.h"
#include "CMatrix.h"
// Inferred view of a matrix as its sixteen numbers.
struct MatrixValues { float value[16]; };

void CGameSettings::SerializeDelta(const CMatrix &base, CMatrix &value) {
    const MatrixValues &defaults = reinterpret_cast<const MatrixValues &>(base);
    MatrixValues &values = reinterpret_cast<MatrixValues &>(value);
    bool same = true;
    if (SerializingOut()) {
        for (unsigned int i = 0; i < 16; ++i) {
            if (defaults.value[i] != values.value[i]) { same = false; break; }
        }
    }
    SerializeValue(same);
    if (!same) {
        for (unsigned int i = 0; i < 16; ++i) {
            bool changed = false;
            if (SerializingOut() && defaults.value[i] != values.value[i]) changed = true;
            SerializeValue(changed);
            if (changed) SerializeValue(values.value[i]);
        }
    }
}
