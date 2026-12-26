// AI-assisted scoped reconstruction from GR8E69; see docs/Collision.md. The
// header name is a project choice.
// The table keeps CVolBox entries for Create, TransformedCopy, visibility and
// extents, so CCDBVolBox derives from CVolBox.
#ifndef GAME_CDBGEOM_H
#define GAME_CDBGEOM_H
#include "Box.h"
#include "CDBObject.h"
#include "CDBTriangle.h"


class CCDBVolBox : public CVolBox {
  public:
    CCDBVolBox(const CDBBox &);
    virtual EClsnState TestCollision(const IVolume &other, CCollision &collision, bool flag) const {
        return CVolBox::TestCollision(other, collision, flag);
    }
    virtual EClsnState TestCollision(const CVolBox &other, CCollision &collision, bool flag) const {
        return CVolBox::TestCollision(other, collision, flag);
    }
    virtual EClsnState TestCollision(const CVolSphere &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CVolCapsule &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CCDBObject &other, CCollision &collision, bool flag) const {
        return CVolBox::TestCollision(other, collision, flag);
    }
    virtual EClsnState TestCollision(const CVolFiber &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CAnimatedVolume &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CVector3 &other, CCollision &collision, bool flag) const {
        return CVolBox::TestCollision(other, collision, flag);
    }
    virtual EClsnState TestCollision(const CWorldVolume &, CCollision &, bool) const { return (EClsnState)0; }
    virtual EClsnState TestCollision(const CLine3 &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CPlane &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CTriangle &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CCSGVolume &, CCollision &, bool) const;
};

#endif
