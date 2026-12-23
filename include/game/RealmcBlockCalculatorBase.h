// Scoped base-class view; virtual slots and offsets come from blockcalculator.cpp.
#ifndef GAME_REALMC_BLOCK_CALCULATOR_BASE_H
#define GAME_REALMC_BLOCK_CALCULATOR_BASE_H
#pragma interface
#include "RealmcDriver.h"
namespace Realmc {
class BlockCalculator {
public:
    virtual void Clear() = 0;
    virtual int GetResult() = 0;
    virtual void SetFileInfo(const CardID &, const FileInfo &) = 0;
    virtual ~BlockCalculator() {}
};
}
#endif
