// AI-assisted reconstruction from GR8E69. See docs/Paths.md.
#ifndef GAME_CAISPLINE_PATH_MODULE_H
#define GAME_CAISPLINE_PATH_MODULE_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "CAILocomotion.h"
#include "CVector3.h"
class CAIAreaPathFinding;
class CAISplinePath;
class CAISplinePathSegment;
class CAISplinePathModule;

class CAISplinePathBreakdownPoint {
  public:
    CVector3 position;
    CAISplinePathBreakdownPoint();
    ~CAISplinePathBreakdownPoint();
    bool WasCrossedDistance(const CVector3 &, float *);
};

class CAISplinePathTraversal {
  public:
    int state;
    float parameter, previousDistanceSquared;
    unsigned int segmentIndex;
    CAISplinePath *path;
    CAISplinePathSegment *segment;
    unsigned char unknown18[8];
    CAISplinePathBreakdownPoint nextPoint;
    CAISplinePathTraversal();
    ~CAISplinePathTraversal();
    float GetCurrentParameterValue(float, const CVector3 &);
    void MakeModifiedNextPoint();
    void SetupNextSegmentForward(const CVector3 &);
    void PrepareForTraversalForward(CAISplinePath *, bool, CAIAreaPathFinding *);
    void RestartForwardTraversal(CAIAreaPathFinding *);
    void ContinueTraversalForwardAStar(CAIPhysics *, CAIAreaPathFinding *);
    void GetNextPointForward(const CVector3 &, const CVector3 &, CVector3 *, BSObject *, CAISplinePathModule *, CAIAreaPathFinding *);
    void GetFinalPointForward(CVector3 *);
    void GetCurrentDerivative(CVector3 *);
};

class CAISplinePathModule : public IAILocomotionMethod {
  public:
    CAISplinePathModule(CAIPhysics *, CAIAreaPathFinding *, CAILocomotion *, BSObject *);
    CAIPhysics *physics;
    CAIAreaPathFinding *areaPathFinding;
    CAILocomotion *locomotion;
    BSObject *scriptObject;
    unsigned char unknown14[12];
    CAISplinePathTraversal traversal;
    void StartSplinePathWalkForward(CAISplinePath *);
    void WalkNextSplinePathPoint();
    void StopSplinePathWalk();
    void ContinueSplinePathWalk();
    void LoopSplinePathWalk();
    virtual int GetWalkType();
    virtual void StopWalk();
};

#endif
