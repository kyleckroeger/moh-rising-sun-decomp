// AI-assisted scoped reconstruction from GR8E69; see docs/Collision.md. The
// header name is a project choice.
#ifndef GAME_BOX_H
#define GAME_BOX_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "Volume.h"

class CVolBox : public IVolume {
  public:
    void SetCorners(const CVector3 &, const CVector3 &);
    virtual ~CVolBox() {}
    virtual IVolume *Create() const;
    virtual void TransformedCopy(const IVolume &, const CMatrix &);
    virtual EClsnState TestCollision(const IVolume &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CVolBox &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CVolSphere &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CVolCapsule &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CCDBObject &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CVolFiber &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CAnimatedVolume &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CWorldVolume &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CVector3 &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CLine3 &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CPlane &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CTriangle &, CCollision &, bool) const;
    virtual int TestVisibility(CDrawContext &) const;
    virtual void GetExtents(CVector3 &, CVector3 &) const;
    virtual EClsnState TestCollision(const CCSGVolume &, CCollision &, bool) const;
    // The half sizes and the frame, as CCDBVolBox's constructor fills them; names descriptive.
#ifdef GAME_WHOLE_FILE
    // Inline in the class: box.cpp emits them all with the class table, and their constants end its pool in this order,
    // 1.0f for each function that copies a vector. Which of the vector functions comes where is not proven.
    CVolBox() {}
    CVolBox(const CVolBox &src)
        : halfWidth(src.halfWidth), halfDepth(src.halfDepth), halfHeight(src.halfHeight), axisX(src.axisX),
          axisY(src.axisY), axisZ(src.axisZ), center(src.center) {}
    CVolBox &operator=(const CVolBox &other) {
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
    void SetCenter(const CVector3 &c) { center = c; }
    void SetBasis(const CVector3 &x, const CVector3 &y, const CVector3 &z) {
        axisX = x;
        axisY = y;
        axisZ = z;
    }
    void SetWidth(float w) { halfWidth = w * 0.5f; }
    void SetDepth(float d) { halfDepth = d * 0.5f; }
    void SetHeight(float h) { halfHeight = h * 0.5f; }
#ifdef GAME_BOX_STAND_INS
    // Stand-ins. Four more 1.0f follow the setters' constants. Frontline's class has inline GetCenter and GetAxis; the
    // other two are unknown. Only box.cpp sees them.
    CVector3 GetCenter() const { return center; }
    CVector3 GetAxis(int i) const { return (&axisX)[i]; }
    CVector3 UnknownVector1() const { return center; }
    CVector3 UnknownVector2() const { return center; }
#endif
#else
    CVolBox() {}
    CVolBox(const CVolBox &);
    CVolBox &operator=(const CVolBox &); // Body in BoxSetters.h.
    // Bodies in BoxSetters.h.
    void SetBasis(const CVector3 &x, const CVector3 &y, const CVector3 &z);
    void SetWidth(float w);
    void SetDepth(float d);
    void SetHeight(float h);
    void SetCenter(const CVector3 &c);
#endif
    // Consecutive words at +4, +8, +12. The copy constructor loads them individually.
    float halfWidth, halfDepth, halfHeight;
    CVector3 axisX;
    CVector3 axisY;
    CVector3 axisZ;
    CVector3 center;
};

#endif
