// AI-assisted scoped reconstruction from GR8E69; see docs/Collision.md. The
// header name is a project choice.
// 32 bytes (CVolSphere::Create allocates 32). The radius at +12 and center at
// +16 are established by GetRadius/SetRadius and GetExtents; +4 is unknown.
#ifndef GAME_SPHERE_H
#define GAME_SPHERE_H
#include "Volume.h"

#ifdef GAME_WHOLE_FILE
extern "C" void *DWI_alloc(const char *, int, int);
#endif

class CVolSphere : public IVolume {
  public:
    virtual ~CVolSphere() {}
#ifdef GAME_WHOLE_FILE
    // Create's label names this header, and every file that includes the header stores it, but Create
    // itself stands first in sphere.cpp. So the class had an inline allocator.
    static void *operator new(unsigned int size) { return DWI_alloc("source/volume/sphere.h:29", size, 1024); }
    static void *operator new(unsigned int, void *storage) { return storage; } // AllocateSphereVolume has no null check.
#endif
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
    virtual void SetRadius(float r) { radius = r; }
    virtual float GetRadius() const { return radius; }
    virtual EClsnState TestCollision(const CCSGVolume &, CCollision &, bool) const;
    unsigned char unknown_04[8];
    float radius;
    CVector3 center;
    CVolSphere() {}
    CVector3 GetCenter() const { return center; }
    CVolSphere(float r, const CVector3 &c) : radius(r), center(c) {}
#ifdef GAME_WHOLE_FILE
    // Stand-ins. sphere.cpp emits every inline member of the class, and its literals hold three more 1.0f than the
    // members above explain; copying a vector stores one. These three are a guess: Frontline's class has the last two.
    CVolSphere(const CVolSphere &other) : radius(other.radius), center(other.center) {}
    CVolSphere &operator=(const CVolSphere &other) {
        radius = other.radius;
        center = other.center;
        return *this;
    }
    void SetCenter(const CVector3 &c) { center = c; }
#endif
};

#endif
