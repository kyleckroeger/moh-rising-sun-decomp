// AI-assisted reconstruction from GR8E69. See docs/Paths.md.
#ifndef GAME_IAILOCOMOTION_METHOD_H
#define GAME_IAILOCOMOTION_METHOD_H
#pragma interface
#include "CAIModule.h"

// One way of walking: the spline module or the A* module.
class IAILocomotionMethod : public CAIModule {
  public:
    virtual int GetWalkType() = 0;
    virtual void StopWalk() = 0;
};

#endif
