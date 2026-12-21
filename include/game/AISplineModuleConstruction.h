// AI-assisted GR8E69 module lifetime. Included from AIModuleConstruction.h.
#ifndef GAME_AISPLINEMODULECONSTRUCTION_H
#define GAME_AISPLINEMODULECONSTRUCTION_H
#pragma interface

class CAISplinePathModule : public IAILocomotionMethod {
  public:
    CAISplinePathModule(CAIPhysics *, CAIAreaPathFinding *, CAILocomotion *, BSObject *);
    virtual int GetWalkType();
    virtual void StopWalk();
    CAIPhysics *physics;
    CAIAreaPathFinding *areaPathFinding;
    CAILocomotion *locomotion;
    BSObject *scriptObject;
    unsigned char unknown_14[12];
    CAISplinePathTraversal traversal;
};

#endif
