#ifndef BOXSETTERS_H
#define BOXSETTERS_H
#include "Box.h"
#ifndef GAME_WHOLE_FILE // Whole files get these bodies from Box.h.
// Inferred inline bodies for the setters CVolBox declares; the names come from Frontline. They
// live outside Box.h because that header's implementation unit emits every inline defined there.
inline CVolBox::CVolBox(const CVolBox &src)
    : halfWidth(src.halfWidth), halfDepth(src.halfDepth), halfHeight(src.halfHeight), axisX(src.axisX),
      axisY(src.axisY), axisZ(src.axisZ), center(src.center) {}
inline void CVolBox::SetBasis(const CVector3 &x, const CVector3 &y, const CVector3 &z) {
    axisX = x;
    axisY = y;
    axisZ = z;
}
inline void CVolBox::SetWidth(float w) {
    halfWidth = w * 0.5f;
}
inline void CVolBox::SetDepth(float d) {
    halfDepth = d * 0.5f;
}
inline void CVolBox::SetHeight(float h) {
    halfHeight = h * 0.5f;
}
inline void CVolBox::SetCenter(const CVector3 &c) {
    center = c;
}
inline CVolBox &CVolBox::operator=(const CVolBox &other) {
    if (&other != this) {
        halfWidth = other.halfWidth;
        halfDepth = other.halfDepth;
        halfHeight = other.halfHeight;
        axisX = other.axisX;
        axisY = other.axisY;
        axisZ = other.axisZ;
        center = other.center;
    }
    return *this;
}
#endif
#endif
