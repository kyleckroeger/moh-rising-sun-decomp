// Lines in two and three dimensions: whether they are points, where they cross, and what on them is nearest. See docs/Geometry.md.
#include "CLine2.h"
#include "CLine3.h"
#include "CollisionVector.h"

int CLine2::Intersect(const CLine2 &other, float margin, CVector2 *out) const {
    CVector2 a = end;
    a -= start;
    CVector2 b = other.end;
    b -= other.start;
    float upper = 1.0f - margin;
    float t = (b.y * (other.start.x - start.x) + b.x * (start.y - other.start.y)) / (a.x * b.y - a.y * b.x);
    if (t < margin || t > upper) {
        return 0;
    }
    float u = (a.x * (other.start.y - start.y) + a.y * (start.x - other.start.x)) / (a.y * b.x - a.x * b.y);
    if (u < margin || !(u <= upper)) {
        return 0;
    }
    if (out) {
        a *= t;
        *out = start;
        *out += a;
    }
    return 1;
}

float CLine2::GetClosestPointSquared(const CVector2& point,CVector2* out) const {
    CVector2 direction=end;
    direction-=start;
    CVector2 delta=point;
    delta-=start;
    float dot=direction.Dot(delta);
    float squaredLength=direction.LengthSquared();
    CVector2 closest;
    if (!(dot<squaredLength)) closest=end;
    else if (!(dot>=0.0f)) closest=start;
    else {
        direction*=dot/squaredLength;
        closest=start;
        closest+=direction;
    }
    if(out) *out=closest;
    closest-=point;
    return closest.LengthSquared();
}

int CLine2::IsDegenerate() const {
    CVector2 direction;
    direction.Set(end.x - start.x, end.y - start.y);
    return direction.x == 0 && direction.y == 0;
}

// The numbered functions stand in for ones that the linker dropped: only their constants are left. The rest is a guess.
void RemovedFunction1(float *out) {
    out[0] = 1.0f;
}

static inline float DotComponents(const CVector3& a,const CVector3& b){
    return a.x*b.x+a.y*b.y+a.z*b.z;
}
static inline void ScaleComponents(CVector3& out,const CVector3& v,float s){
    out.x=v.x*s;
    out.y=v.y*s;
    out.z=v.z*s;
}
void CLine3::GetProjection(const CVector3& point,CVector3& out,float& t) const {
    if(!IsDegenerate()) {
        CVector3 delta;
        delta.Set(point.x-start.x,point.y-start.y,point.z-start.z);
        t=DotComponents(direction,delta)/CachedLengthSquared();
        ScaleComponents(out,direction,t);
        out+=start;
    }
    else {
        out=start;
        t=0.5f;
    }
}

void RemovedFunction2(float *out) {
    out[0] = 1.0f;
    out[1] = 0.0001f;
    out[2] = 0.0f;
}

// One inline level further out than VisibilityDot: the sum stays in the result's register.
static inline float Dot(const CVector3 &a, const CVector3 &b) { return VisibilityDot(a, b); }
bool CLine3::GetSquaredDistanceBetweenSegments(const CLine3 &other, float &fS,
                                               float &fT,
                                               float *pfSqrDist) const {
  CVector3 kDiff;
  CollisionSub(kDiff, start, other.start);
  float fA00 = CachedLengthSquared();
  float fA01 = -VisibilityDot(direction, other.direction);
  float fA11 = other.CachedLengthSquared();
  float fB0 = Dot(direction, kDiff);
  float fB1 = -Dot(other.direction, kDiff);
  float fC = Dot(kDiff, kDiff);
  float fDet = (float)fabs(fA00 * fA11 - fA01 * fA01);
  float fSqrDist;
  bool parallel;
  float fTmp;

  parallel = fDet < 1e-5f;
  if (parallel == false) {
    fS = fA01 * fB1 - fA11 * fB0;
    fT = fA01 * fB0 - fA00 * fB1;

    if (fS >= 0.0f) {
      if (fS <= fDet) {
        if (fT >= 0.0f) {
          if (fT <= fDet) {
            float fInvDet = 1.0f / fDet;
            fS *= fInvDet;
            fT *= fInvDet;
            fSqrDist = fS * (fA00 * fS + fA01 * fT + 2.0f * fB0) +
                       fT * (fA01 * fS + fA11 * fT + 2.0f * fB1) + fC;
          } else {
            fT = 1.0f;
            fTmp = fA01 + fB0;
            if (fTmp >= 0.0f) {
              fS = 0.0f;
              fSqrDist = fA11 + 2.0f * fB1 + fC;
            } else if (-fTmp >= fA00) {
              fS = 1.0f;
              fSqrDist = fA00 + fA11 + fC + 2.0f * (fB1 + fTmp);
            } else {
              fS = -fTmp / fA00;
              fSqrDist = fTmp * fS + fA11 + 2.0f * fB1 + fC;
            }
          }
        } else {
          fT = 0.0f;
          if (fB0 >= 0.0f) {
            fS = 0.0f;
            fSqrDist = fC;
          } else if (-fB0 >= fA00) {
            fS = 1.0f;
            fSqrDist = fA00 + 2.0f * fB0 + fC;
          } else {
            fS = -fB0 / fA00;
            fSqrDist = fB0 * fS + fC;
          }
        }
      } else {
        if (fT >= 0.0f) {
          if (fT <= fDet) {
            fS = 1.0f;
            fTmp = fA01 + fB1;
            if (fTmp >= 0.0f) {
              fT = 0.0f;
              fSqrDist = fA00 + 2.0f * fB0 + fC;
            } else if (-fTmp >= fA11) {
              fT = 1.0f;
              fSqrDist = fA00 + fA11 + fC + 2.0f * (fB0 + fTmp);
            } else {
              fT = -fTmp / fA11;
              fSqrDist = fTmp * fT + fA00 + 2.0f * fB0 + fC;
            }
          } else {
            fTmp = fA01 + fB0;
            if (-fTmp <= fA00) {
              fT = 1.0f;
              if (fTmp >= 0.0f) {
                fS = 0.0f;
                fSqrDist = fA11 + 2.0f * fB1 + fC;
              } else {
                fS = -fTmp / fA00;
                fSqrDist = fTmp * fS + fA11 + 2.0f * fB1 + fC;
              }
            } else {
              fS = 1.0f;
              fTmp = fA01 + fB1;
              if (fTmp >= 0.0f) {
                fT = 0.0f;
                fSqrDist = fA00 + 2.0f * fB0 + fC;
              } else if (-fTmp >= fA11) {
                fT = 1.0f;
                fSqrDist = fA00 + fA11 + fC + 2.0f * (fB0 + fTmp);
              } else {
                fT = -fTmp / fA11;
                fSqrDist = fTmp * fT + fA00 + 2.0f * fB0 + fC;
              }
            }
          }
        } else {
          if (-fB0 < fA00) {
            fT = 0.0f;
            if (fB0 >= 0.0f) {
              fS = 0.0f;
              fSqrDist = fC;
            } else {
              fS = -fB0 / fA00;
              fSqrDist = fB0 * fS + fC;
            }
          } else {
            fS = 1.0f;
            fTmp = fA01 + fB1;
            if (fTmp >= 0.0f) {
              fT = 0.0f;
              fSqrDist = fA00 + 2.0f * fB0 + fC;
            } else if (-fTmp >= fA11) {
              fT = 1.0f;
              fSqrDist = fA00 + fA11 + fC + 2.0f * (fB0 + fTmp);
            } else {
              fT = -fTmp / fA11;
              fSqrDist = fTmp * fT + fA00 + 2.0f * fB0 + fC;
            }
          }
        }
      }
    } else {
      if (fT >= 0.0f) {
        if (fT <= fDet) {
          fS = 0.0f;
          if (fB1 >= 0.0f) {
            fT = 0.0f;
            fSqrDist = fC;
          } else if (-fB1 >= fA11) {
            fT = 1.0f;
            fSqrDist = fA11 + 2.0f * fB1 + fC;
          } else {
            fT = -fB1 / fA11;
            fSqrDist = fB1 * fT + fC;
          }
        } else {
          fTmp = fA01 + fB0;
          if (fTmp < 0.0f) {
            fT = 1.0f;
            if (-fTmp >= fA00) {
              fS = 1.0f;
              fSqrDist = fA00 + fA11 + fC + 2.0f * (fB1 + fTmp);
            } else {
              fS = -fTmp / fA00;
              fSqrDist = fTmp * fS + fA11 + 2.0f * fB1 + fC;
            }
          } else {
            fS = 0.0f;
            if (fB1 >= 0.0f) {
              fT = 0.0f;
              fSqrDist = fC;
            } else if (-fB1 >= fA11) {
              fT = 1.0f;
              fSqrDist = fA11 + 2.0f * fB1 + fC;
            } else {
              fT = -fB1 / fA11;
              fSqrDist = fB1 * fT + fC;
            }
          }
        }
      } else {
        if (fB0 < 0.0f) {
          fT = 0.0f;
          if (-fB0 >= fA00) {
            fS = 1.0f;
            fSqrDist = fA00 + 2.0f * fB0 + fC;
          } else {
            fS = -fB0 / fA00;
            fSqrDist = fB0 * fS + fC;
          }
        } else {
          fS = 0.0f;
          if (fB1 >= 0.0f) {
            fT = 0.0f;
            fSqrDist = fC;
          } else if (-fB1 >= fA11) {
            fT = 1.0f;
            fSqrDist = fA11 + 2.0f * fB1 + fC;
          } else {
            fT = -fB1 / fA11;
            fSqrDist = fB1 * fT + fC;
          }
        }
      }
    }
  } else {
    if (fA01 > 0.0f) {
      if (fB0 >= 0.0f) {
        fS = 0.0f;
        fT = 0.0f;
        fSqrDist = fC;
      } else if (-fB0 <= fA00) {
        fS = -fB0 / fA00;
        fT = 0.0f;
        fSqrDist = fB0 * fS + fC;
      } else {
        fS = 1.0f;
        fTmp = fA00 + fB0;
        if (-fTmp >= fA01) {
          fT = 1.0f;
          fSqrDist = fA00 + fA11 + fC + 2.0f * (fA01 + fB0 + fB1);
        } else {
          fT = -fTmp / fA01;
          fSqrDist =
              fA00 + 2.0f * fB0 + fC + fT * (fA11 * fT + 2.0f * (fA01 + fB1));
        }
      }
    } else {
      if (-fB0 >= fA00) {
        fS = 1.0f;
        fT = 0.0f;
        fSqrDist = fA00 + 2.0f * fB0 + fC;
      } else if (fB0 <= 0.0f) {
        fS = -fB0 / fA00;
        fT = 0.0f;
        fSqrDist = fB0 * fS + fC;
      } else {
        fS = 0.0f;
        if (fB0 >= -fA01) {
          fT = 1.0f;
          fSqrDist = fA11 + 2.0f * fB1 + fC;
        } else {
          fT = -fB0 / fA01;
          fSqrDist = fC + fT * (2.0f * fB1 + fA11 * fT);
        }
      }
    }
  }
  if (pfSqrDist)
    *pfSqrDist = (float)fabs(fSqrDist);
  return parallel;
}

int CLine3::IsDegenerate() const {
    return CachedLengthSquared()<1.0e-12f;
}
