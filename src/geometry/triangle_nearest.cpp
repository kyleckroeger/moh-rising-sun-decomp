// AI-assisted reconstruction using CC0 Frontline references and GR8E69
// evidence. Provenance and validation:
// docs/research/collision-distance-traversal.md.

#include "CDBTriangle.h"
#include "CollisionVector.h"

CVector3 CCDBTriangle::GetNearestPoint(const CVector3 &point, float *outS,
                                       float *outT) const {
  CVector3 e0, e1, diff;
  CollisionSub(e0, b, a);
  CollisionSub(e1, c, a);
  CollisionSub(diff, a, point);
  CVector3 p;
  DotDotDot(p, e0, e1, diff, e0);
  float a00 = p.x;
  float a01 = p.y;
  float b0 = p.z;
  DotDotDot(p, e0, e1, diff, e1);
  float a11 = p.y;
  float b1 = p.z;
  float numer, denom, tmp0, tmp1;
  float det = (float)fabs(a00 * a11 - a01 * a01);
  float s = a01 * b1 - a11 * b0;
  float t = a01 * b0 - a00 * b1;

  if (!(s + t > det)) {
    if (!(s >= 0.0f)) {
      if (!(t >= 0.0f)) {
        if (!(b0 >= 0.0f)) {
          t = 0.0f;
          if (-b0 >= a00)
            s = 1.0f;
          else
            s = -b0 / a00;
        } else {
          s = 0.0f;
          if (b1 >= 0.0f)
            t = 0.0f;
          else if (-b1 >= a11)
            t = 1.0f;
          else
            t = -b1 / a11;
        }
      } else {
        s = 0.0f;
        if (b1 >= 0.0f)
          t = 0.0f;
        else if (-b1 >= a11)
          t = 1.0f;
        else
          t = -b1 / a11;
      }
    } else if (!(t >= 0.0f)) {
      t = 0.0f;
      if (b0 >= 0.0f)
        s = 0.0f;
      else if (-b0 >= a00)
        s = 1.0f;
      else
        s = -b0 / a00;
    } else {
      float inverse = 1.0f / det;
      s *= inverse;
      t *= inverse;
    }
  } else {
    if (!(s >= 0.0f)) {
      tmp0 = a01 + b0;
      tmp1 = a11 + b1;
      if (!(tmp1 <= tmp0)) {
        numer = tmp1 - tmp0;
        denom = a00 - 2.0f * a01 + a11;
        if (numer >= denom) {
          s = 1.0f;
          t = 0.0f;
        } else {
          s = numer / denom;
          t = 1.0f - s;
        }
      } else {
        s = 0.0f;
        if (tmp1 <= 0.0f)
          t = 1.0f;
        else if (!(b1 < 0.0f))
          t = 0.0f;
        else
          t = -b1 / a11;
      }
    } else if (!(t >= 0.0f)) {
      tmp0 = a01 + b1;
      tmp1 = a00 + b0;
      if (!(tmp1 <= tmp0)) {
        numer = tmp1 - tmp0;
        denom = a00 - 2.0f * a01 + a11;
        if (!(numer < denom)) {
          t = 1.0f;
          s = 0.0f;
        } else {
          t = numer / denom;
          s = 1.0f - t;
        }
      } else {
        t = 0.0f;
        if (!(tmp1 > 0.0f))
          s = 1.0f;
        else if (!(b0 < 0.0f))
          s = 0.0f;
        else
          s = -b0 / a00;
      }
    } else {
      numer = a11 + b1 - a01 - b0;
      if (!(numer > 0.0f)) {
        s = 0.0f;
        t = 1.0f;
      } else {
        denom = a00 - 2.0f * a01 + a11;
        if (!(numer < denom)) {
          s = 1.0f;
          t = 0.0f;
        } else {
          s = numer / denom;
          t = 1.0f - s;
        }
      }
    }
  }

  CVector3 step, result;
  CollisionScale(step, e0, s);
  CollisionSum(result, a, step);
  CollisionScale(step, e1, t);
  CollisionAdd(result, step);
  if (outS)
    *outS = s;
  if (outT)
    *outT = t;
  return result;
}
