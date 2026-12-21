// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "EAGLTransform.h"
#include <math.h>

static inline void ExtractRotation(COORD4 *q, const float *basis) {
    float trace = basis[0] + basis[4] + basis[8];
    if (trace > 0.0f) {
        trace = sqrtf(trace + 1.0f);
        q->w = trace * 0.5f;
        trace = 0.5f / trace;
        q->x = (basis[5] - basis[7]) * trace;
        q->y = (basis[6] - basis[2]) * trace;
        q->z = (basis[1] - basis[3]) * trace;
    } else {
        // Use the largest diagonal term when the trace is nonpositive.
        int largest = basis[4] > basis[0] ? 4 : 0;
        const float *selected = &basis[largest];
        if (basis[8] > *selected) {
            trace = sqrtf((basis[8] - (basis[0] + basis[4])) + 1.0f);
            q->z = trace * 0.5f;
            if (trace != 0.0f) {
                trace = 0.5f / trace;
            }
            q->w = (basis[1] - basis[3]) * trace;
            q->x = (basis[6] + basis[2]) * trace;
            q->y = (basis[7] + basis[5]) * trace;
        } else if (largest) {
            trace = sqrtf((basis[4] - (basis[8] + basis[0])) + 1.0f);
            q->y = trace * 0.5f;
            if (trace != 0.0f) {
                trace = 0.5f / trace;
            }
            q->w = (basis[6] - basis[2]) * trace;
            q->z = (basis[5] + basis[7]) * trace;
            q->x = (basis[3] + basis[1]) * trace;
        } else {
            trace = sqrtf((basis[0] - (basis[4] + basis[8])) + 1.0f);
            q->x = trace * 0.5f;
            if (trace != 0.0f) {
                trace = 0.5f / trace;
            }
            q->w = (basis[5] - basis[7]) * trace;
            q->y = (basis[1] + basis[3]) * trace;
            q->z = (basis[2] + basis[6]) * trace;
        }
    }
}

void EAGL::Transform::ExtractQuatTrans(COORD4 *q, COORD4 *t) const {
    float basis[9];
    basis[0] = m[0][0];
    basis[1] = m[0][1];
    basis[2] = m[0][2];
    basis[3] = m[1][0];
    basis[4] = m[1][1];
    basis[5] = m[1][2];
    basis[6] = m[2][0];
    basis[7] = m[2][1];
    basis[8] = m[2][2];
    ExtractRotation(q, basis);
    t->x = m[3][0];
    t->y = m[3][1];
    t->z = m[3][2];
    t->w = m[3][3];
}
