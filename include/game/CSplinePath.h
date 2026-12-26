// AI-assisted reconstruction from GR8E69. See docs/Paths.md.
// The curve a bot follows between area nodes.
#ifndef GAME_CSPLINE_PATH_H
#define GAME_CSPLINE_PATH_H
#include "CVector3.h"
class CAreaPathNode;
class CAreaSearchNode;

class CSplinePath {
  public:
    CVector3 control[4];      // +0x00
    CVector3 samples[10];     // +0x40
    CVector3 direction;       // +0xe0
    CVector3 destination;     // +0xf0
    CVector3 handles[2];     // +0x100, +0x110
    unsigned int sampleIndex; // +0x120
    unsigned int sampleCount; // +0x124

    CSplinePath();
    void GetTargetPos(const CVector3 &, CVector3 &);
    void CalcSplinePoints(CAreaPathNode *, CAreaPathNode *);
    void AddSplinePoint(CAreaSearchNode *, CAreaPathNode *);
    void SplineSetup(CVector3 &, CVector3 &, CAreaSearchNode *);
};

#endif
