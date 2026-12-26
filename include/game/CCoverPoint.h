// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
// A cover point; the script object's native trigger is one. Its first word holds the state
// bits below; their names follow the accessors.
#ifndef GAME_CCOVER_POINT_H
#define GAME_CCOVER_POINT_H
#include "CVector3.h"
class CAIObject;

class CCoverPoint {
  public:
    CCoverPoint();
    void InitFlags();
#ifdef GAME_WHOLE_FILE
    int CheckLineCollision(const CVector3 &, const CVector3 &, CVector3 &) const; // Stand-in; see CoverPoint.cpp.
#endif
    int GetStyle() const;
    void GetModifiedPosition(CVector3 &) const;
    CVector3 GetPeekLocation();
    void GetDirectionVector(CVector3 &) const;
    void FixHeight();
    int Team() const;
    int IsBlocked(const CVector3 &);
    int ProvidesCover(const CVector3 &, const CVector3 *, const CAIObject *) const;
    int IsOccupied() const;
    int IsValid() const;
    int IsAvailable() const;
    int FlagAsOccupied();
    void FlagAsUnoccupied();
    void SetOutOfArea(bool);
    void Invalidate();

    unsigned int unknownHigh : 16;
    unsigned int unknownBits : 13;
    unsigned int outOfArea : 1;
    unsigned int invalid : 1;
    unsigned int occupied : 1;
};

#endif
