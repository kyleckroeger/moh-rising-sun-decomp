// AI-assisted reconstruction from GR8E69. Views of the bot area classes in source/BOT/BotArea.cpp;
// class names come from the symbol table, sizes from array strides, and member names are
// inferred. See docs/Behaviors.md.
#ifndef GAME_BOT_AREA_H
#define GAME_BOT_AREA_H
#include "AISplinePath.h"
struct JumpData {
    float startStorage[4];
    CVector3 &StartPoint() { return *(CVector3 *)startStorage; }
    const CVector3 &StartPoint() const { return *(const CVector3 *)startStorage; }
    float pointStorage[4]; // The static array has no vector construction.
    CVector3 &JumpPoint() { return *(CVector3 *)pointStorage; }
    const CVector3 &JumpPoint() const { return *(const CVector3 *)pointStorage; }
    unsigned short startIndex;
    unsigned short destinationIndex;
    unsigned char unknown24[12];
};
class CBotArea {
  public:
    JumpData *GetJumpData();
    signed char jumpIndex; // +0x00; negative for none.
    unsigned char unknown01[3];
    float openRatio; // +0x04
    unsigned char unknown08[8];
};
class CBotObject;
class CAreaEdge {
  public:
    int CalcCoverScore(int, const CVector3 &, const CVector3 &, CBotObject *, float, float, int);
    int GetThreatPositions(CBotObject *);
    void GetMidPoint(CVector3 &);
    void GetEdgeVector(CVector3 &);
    void GetEdgePoints(CVector3 &, CVector3 &);
    signed char coverPoints; // +0x00; a cover edge has a positive count.
    unsigned char unknown01[3];
    int checkEndpoint[2];    // +0x04, flags set by CalcCheckEdges.
    int coverData;         // +0x0c; a cover edge has this set.
    unsigned short vertex0;  // +0x10
    unsigned short vertex1;  // +0x12
    unsigned char unknown14[0x20 - 0x14];
    CVector3 normal;          // +0x20, used for the XY facing test.
    CAreaEdge *adjacent[2];   // +0x30
    unsigned char unknown38[8];
};
#endif
