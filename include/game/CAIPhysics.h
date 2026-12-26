// AI-assisted reconstruction from GR8E69. See docs/Paths.md.
#ifndef GAME_CAIPHYSICS_H
#define GAME_CAIPHYSICS_H
#include "CAIModule.h"
#include "CVector3.h"

// Original tags; component names describe the observed storage.
struct CAIFilterRealEulerDirection { CVector3 angles; };
struct CAIFilterRealCoordinateAxes { CVector3 axis0, axis1, axis2; };
void CalculateDirectionsFromCoord(CAIFilterRealEulerDirection &, CAIFilterRealCoordinateAxes &);

class CAIPhysics : public CAIModule {
  public:
    CAIPhysics();
    virtual ~CAIPhysics();
    void UpdateOrientationFrom(const CVector3 &, const CVector3 &, const CVector3 &);
    void UpdatePositionFrom(const CVector3 &);
#ifdef GAME_WHOLE_FILE
    CVector3 GetPosition() const; // Stand-in; see AIPhysics.cpp.
#endif
    unsigned char unknown04[12];
    CVector3 position;                          // +0x10
    CAIFilterRealEulerDirection eulerDirection; // +0x20
    CAIFilterRealCoordinateAxes axes;           // +0x30; axis1 points forward.
    float movementLength;                       // +0x60
    unsigned char unknown64[12];
    CVector3 displacement;                      // +0x70
};

#endif
