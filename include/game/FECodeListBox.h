// AI-assisted reconstruction from GR8E69. See docs/Frontend.md. The header name follows the source file's.
#ifndef GAME_FECODE_LIST_BOX_H
#define GAME_FECODE_LIST_BOX_H
#pragma interface
#include "FEListBox.h"
#include "FEColor.h"

class FEGameInterface;
// 196 bytes: CreateObject and Clone both allocate that much. Member names are inferred from use.
class FECodeListBox : public FEObject {
  public:
    typedef void (*SelectCallback)(FECodeListBox *);
    static SelectCallback mpDefaultCallback;
    FECodeListBox();
    FECodeListBox(const FECodeListBox &, bool);
    virtual ~FECodeListBox();
    void FillAllCells();
    FEObject *Clone(bool);
    void CopyProperties(const FECodeListBox &);
    void SetTotalNumColumns(unsigned long);
    void SetTotalNumRows(unsigned long);
    void ScrollSelection(long, long);
    int ScrollSelection(long, unsigned long &, unsigned long &, unsigned long, unsigned long, bool);
    int CheckMovement(long, long, long, long, long);
    int MakeMove(long, unsigned long &, unsigned long &, unsigned long, unsigned long);
    void Initialize(unsigned long, unsigned long);
    void AllocateStrings(unsigned long, unsigned long);
    void Update(float);
    static void DefaultSelectCallback(FECodeListBox *);
    short *AllocateString();
    void DeallocateString(short *);
    unsigned long CalculateCurrentFromTarget(unsigned long, unsigned long, unsigned long);
    long GetRealColumn(long) const;
    long GetRealRow(long) const;
    void SetCellColor(unsigned long, unsigned long, unsigned long, unsigned long, unsigned long);
    void SetCellScale(unsigned long, unsigned long, const FEPoint &, unsigned long, unsigned long);
    void SetCellJustification(unsigned long, unsigned long, unsigned long, unsigned long, unsigned long);
    FEGameInterface *game;       // +0x58
    unsigned long numColumns;    // +0x5c
    unsigned long numRows;       // +0x60
    unsigned long listFlags;     // +0x64; bit 8 wraps.
    unsigned long totalColumns;  // +0x68
    unsigned long totalRows;     // +0x6c
    unsigned long currentColumn; // +0x70
    unsigned long currentRow;    // +0x74
    unsigned long targetColumn;  // +0x78
    unsigned long targetRow;     // +0x7c
    FEPoint unknown_80;          // +0x80
    FEListBoxCell *cells;        // +0x88
    unsigned long unknown_8c;    // +0x8c
    unsigned long unknown_90;    // +0x90
    unsigned long stringsInUse;  // +0x94
    short **strings;             // +0x98
    short *stringBlock;          // +0x9c
    float blink;                 // +0xa0
    float blinkRate;             // +0xa4
    FEColor selectColor;         // +0xa8
    SelectCallback selectCallback; // +0xb8
    unsigned long unknown_bc;    // +0xbc
    unsigned long unknown_c0;    // +0xc0
};
#endif
