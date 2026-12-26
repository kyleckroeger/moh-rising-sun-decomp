// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
// The zone a soldier's behaviors stay inside.
#ifndef GAME_CAIACTIVITY_ZONE_H
#define GAME_CAIACTIVITY_ZONE_H
#pragma interface
#include "CAIModule.h"
#include "CVector3.h"
class ISceneNode;

class CAIActivityZone : public CAIModule {
  public:
    CAIActivityZone();
    virtual ~CAIActivityZone();
    void Disable();
    void UseMovingTarget(ISceneNode *, float);
    int IsPointUsable(const CVector3 &);
    int mode;           // +0x04; 0 anywhere, 1 around the node, 2 around the point.
    unsigned char unknown08[8];
    CVector3 point;     // +0x10
    ISceneNode *node;   // +0x20
    float radius;       // +0x24
    unsigned char unknown28[8];
};

#endif
