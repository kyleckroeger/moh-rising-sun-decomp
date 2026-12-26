#ifndef GAME_VOL_FRUSTUM_H
#define GAME_VOL_FRUSTUM_H
// AI-assisted scoped view of CVolFrustum; see docs/Rendering.md. Create allocates 304 bytes. The
// bounding sphere's center at +64 and radius at +272 come from the sphere-delegating tests.
#include "Sphere.h"
#include "Frustum.h"
#ifdef GAME_WHOLE_FILE
extern "C" void *DWI_alloc(const char *, int, int);
#endif

class CVolFrustum : public IVolume {
  public:
    unsigned char unknown_4[12];
    CVector3 point16, point32, point48; // +16. Set reads point16 and writes the midpoint to point48.
    CVector3 boundCenter;  // +64
    CPlane planes[6];      // +80
    float boundRadius;     // +272
    float projectionX, projectionY, nearClip, farClip;
    unsigned char unknown_124[304 - 292];
    // The first virtual that is not inline decides where the table is emitted.
    virtual EClsnState TestCollision(const CVolBox &, CCollision &, bool) const;
    virtual ~CVolFrustum();
    virtual void TransformedCopy(const IVolume &, const CMatrix &);
    virtual EClsnState TestCollision(const IVolume &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CVolSphere &, CCollision &, bool) const;
#ifdef GAME_WHOLE_FILE
    // As in Sphere.h: Create, in frustum.cpp, uses the label that every file including this header stores.
    static void *operator new(unsigned int size) { return DWI_alloc("source/volume/frustum.h:20", size, 1024); }
#endif
    virtual IVolume *Create() const;
    CVolFrustum() {}
#ifdef GAME_WHOLE_FILE
    CVector3 UnknownVector() const { return boundCenter; } // Stand-in, as in Sphere.h: frustum.cpp holds one more 1.0f.
#endif
    CVolFrustum(const CVolFrustum &);
    CVolFrustum &operator=(const CVolFrustum &);
    void Set(float, float, float, float);
    void Transform(const CMatrix &);
    virtual EClsnState TestCollision(const CAnimatedVolume &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CCSGVolume &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CWorldVolume &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CVolCapsule &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CVolFiber &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CCDBObject &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CVector3 &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CLine3 &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CPlane &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CTriangle &, CCollision &, bool) const;
    virtual int TestVisibility(CDrawContext &) const;
    virtual void GetExtents(CVector3 &, CVector3 &) const;
};
typedef char CVolFrustumSizeCheck[sizeof(CVolFrustum) == 304 ? 1 : -1];
#endif
