// AI-assisted GR8E69 module lifetime. Included from AIModuleConstruction.h.
#ifndef GAME_AIAREAPATHCONSTRUCTION_H
#define GAME_AIAREAPATHCONSTRUCTION_H
#pragma interface

class CAIAreaPathFinding : public IAILocomotionMethod {
  public:
    CAIAreaPathFinding(CAIPhysics *, CAILocomotion *, BSObject *);
    virtual int GetWalkType();
    virtual void StopWalk();
    void CleanupAStarPathWalk();
    unsigned char unknown_04[0x88 - 4];
    CAreaSearchNodeList solutionPath;
    unsigned char unknown_94[0xc0 - 0x94];
};

#endif
