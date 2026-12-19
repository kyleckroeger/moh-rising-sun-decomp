// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLDraw.h"

using namespace EAGL;
using namespace EAGLInternal;

DynamicModel::DynamicModel()
    : unknown_40(0), capacity(0), count(0), primitives(0), arrays(0) {
    transform.m[0][0] = 1.0f;
    transform.m[0][1] = 0.0f;
    transform.m[0][2] = 0.0f;
    transform.m[0][3] = 0.0f;
    transform.m[1][0] = 0.0f;
    transform.m[1][1] = 1.0f;
    transform.m[1][2] = 0.0f;
    transform.m[1][3] = 0.0f;
    transform.m[2][0] = 0.0f;
    transform.m[2][1] = 0.0f;
    transform.m[2][2] = 1.0f;
    transform.m[2][3] = 0.0f;
    transform.m[3][0] = 0.0f;
    transform.m[3][1] = 0.0f;
    transform.m[3][2] = 0.0f;
    transform.m[3][3] = 1.0f;
}
