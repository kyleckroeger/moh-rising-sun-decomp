// AI-assisted reconstruction from GR8E69. See docs/Frontend.md. The header name follows the source file's.
#ifndef GAME_FEBUTTON_MAP_H
#define GAME_FEBUTTON_MAP_H
#pragma interface
#include "FEngStandard.h"

class FEObject;
class FEGameInterface;
// The package's button table.
// Symbol-backed enum tag; the individual mask values are still unnamed.
enum FEButtonWrapMode { FEButtonWrapNone = 0 };
struct FEVector2;
class FEButtonMap {
  public:
    FEObject **buttons;   // +0x0
    unsigned long count;  // +0x4
    FEButtonMap() : buttons(0), count(0) {}
    ~FEButtonMap() { delete[] buttons; }
    FEObject *GetButtonFrom(FEObject *, long, FEGameInterface *, FEButtonWrapMode);
    void ComputeButtonLocation(FEObject *, FEGameInterface *, FEVector2 &);
    void SetCount(unsigned long);
};
// The message for each direction of GetButtonFrom.
extern unsigned long FEDirection_Message[];
#endif
