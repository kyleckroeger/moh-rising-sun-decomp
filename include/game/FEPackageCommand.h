#ifndef GAME_FEPACKAGECOMMAND_H
#define GAME_FEPACKAGECOMMAND_H
// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#pragma interface
#include "FEngLists.h"

class FEPackageCommand : public FENode {
  public:
    int type;              // +0x14
    unsigned long mask;    // +0x18
    FEPackage *package;    // +0x1c
    FEPackageCommand() {}
};
#endif
