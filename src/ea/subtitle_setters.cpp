// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "RcmpSubtitle.h"

namespace RCMP {
AV_SUBTITLE::AV_SUBTITLE() {
    strID = 0xffffffff;
    a = 255;
    posX = 32;
    posY = 350;
    width = 600;
    height = 50;
    r = 255;
    g = 255;
    frameNumber = 0xffffffff;
    b = 255;
    justifyX = (JUSTIFY_ENUM)2;
    shapeIndex = 0;
    texture = 0;
    source = 0;
    justifyY = (JUSTIFY_ENUM)2;
    wrapped = 0;
}

void AV_SUBTITLE::SetPosX(int value) { posX = value; }
void AV_SUBTITLE::SetPosY(int value) { posY = value; }
void AV_SUBTITLE::SetWidth(unsigned int value) { width = value; }
void AV_SUBTITLE::SetHeight(unsigned int value) { height = value; }
void AV_SUBTITLE::SetStrID(unsigned int value) { strID = value; }
void AV_SUBTITLE::SetFrameNumber(unsigned int value) { frameNumber = value; }
void AV_SUBTITLE::SetJustifyX(JUSTIFY_ENUM value) { justifyX = value; }
void AV_SUBTITLE::SetJustifyY(JUSTIFY_ENUM value) { justifyY = value; }
void AV_SUBTITLE::SetShapeIndex(unsigned int value) { shapeIndex = value; }
void AV_SUBTITLE::SetA(unsigned int value) { a = value; }
void AV_SUBTITLE::SetR(unsigned int value) { r = value; }
void AV_SUBTITLE::SetG(unsigned int value) { g = value; }
void AV_SUBTITLE::SetB(unsigned int value) { b = value; }
}
