// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "RcmpSubtitle.h"

namespace RCMP {
void VD_SUBTITLE::GetPos(float *outX, float *outY) {
    *outX = x;
    *outY = y;
}

void VD_SUBTITLE::SetScale(float newX, float newY) {
    scaleX = newX;
    scaleY = newY;
}

void VD_SUBTITLE::GetScale(float *outX, float *outY) {
    *outX = scaleX;
    *outY = scaleY;
}
}
