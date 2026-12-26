// AI-assisted scoped reconstruction from GR8E69; see docs/Collision.md. The
// header name is a project choice.
#ifndef GAME_CDBOBJECT_H
#define GAME_CDBOBJECT_H
#include "Volume.h"
#include "DwiList.h"
#include "CDB.h"

class CVolSphere;

template <class T>
EClsnState TestCollisionWithTriGroups(const dwi::fast_vec<CDBTriGroup *> &, const T &, CCollision &, bool);

class CCDBObject : public IVolume {
  public:
    CCDBObject(CDB *);
    CCDBObject(const CCDBObject &);
    static void DisablePassThru(bool);
    void Init(CDB *);
    virtual ~CCDBObject();
    virtual EClsnState TestCollision(const IVolume &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CVolBox &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CVolSphere &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CVolCapsule &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CCDBObject &, CCollision &, bool) const { return (EClsnState)0; }
    virtual EClsnState TestCollision(const CVolFiber &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CAnimatedVolume &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CWorldVolume &, CCollision &, bool) const { return (EClsnState)0; }
    virtual EClsnState TestCollision(const CVector3 &, CCollision &, bool) const { return (EClsnState)0; }
    virtual EClsnState TestCollision(const CLine3 &, CCollision &, bool) const;
    virtual EClsnState TestCollision(const CPlane &, CCollision &, bool) const { return (EClsnState)0; }
    virtual EClsnState TestCollision(const CTriangle &, CCollision &, bool) const { return (EClsnState)0; }
    virtual void GetExtents(CVector3 &, CVector3 &) const;
    virtual EClsnState TestCollision(const CCSGVolume &, CCollision &, bool) const;
    EClsnState TestCDBLeafNodeCollision(const CDBLeafNode &, const CVolBox &, CCollision &, bool, dwi::fast_vec<CDBTriGroup *> &) const;
    EClsnState TestCDBLeafNodeCollision(const CDBLeafNode &, const CVolSphere &, CCollision &, bool, dwi::fast_vec<CDBTriGroup *> &) const;
    EClsnState TestCDBLeafNodeCollision(const CDBLeafNode &, const CVolCapsule &, CCollision &, bool, dwi::fast_vec<CDBTriGroup *> &) const;
    EClsnState TestCDBLeafNodeCollision(const CDBLeafNode &, const CAnimatedVolume &, CCollision &, bool, dwi::fast_vec<CDBTriGroup *> &) const;
    EClsnState TestCDBLeafNodeCollision(const CDBLeafNode &, const CLine3 &, CCollision &, bool, dwi::fast_vec<CDBTriGroup *> &) const;
    EClsnState TestCDBBranchNodeCollision(const CDBBranchNode &, const CVolBox &, CCollision &, bool, dwi::fast_vec<CDBTriGroup *> &) const;
    EClsnState TestCDBBranchNodeCollision(const CDBBranchNode &, const CVolSphere &, CCollision &, bool, dwi::fast_vec<CDBTriGroup *> &) const;
    EClsnState TestCDBBranchNodeCollision(const CDBBranchNode &, const CVolCapsule &, CCollision &, bool, dwi::fast_vec<CDBTriGroup *> &) const;
    EClsnState TestCDBBranchNodeCollision(const CDBBranchNode &, const CAnimatedVolume &, CCollision &, bool, dwi::fast_vec<CDBTriGroup *> &) const;
    EClsnState TestCDBBranchNodeCollision(const CDBBranchNode &, const CLine3 &, CCollision &, bool, dwi::fast_vec<CDBTriGroup *> &) const;
    CDB *database;
    unsigned char unknown_08[8];
    CVector3 extentLow;
    CVector3 extentHigh;
};

#endif
