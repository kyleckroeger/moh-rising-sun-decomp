// AI-assisted reconstruction from GR8E69. See docs/Frontend.md. The header name follows the source file's.
#ifndef GAME_FESTRING_H
#define GAME_FESTRING_H
#pragma interface
#include "FEObject.h"
#include "FEngStrings.h"

// Called when a string's label hash is read; the class name is inferred, FEString::pLabelCallback is a symbol.
class FEStringLabelCallback {
  public:
    virtual void LabelRead(class FEString *);
};
class FEString : public FEObject {
  public:
    FEString(unsigned long objectType) : label(0), labelHash(-1) {
        unknown_68 = 0;
        unknown_6c = 0;
        unknown_70 = 0;
        type = objectType;
    }
    FEString(const FEString &, bool);
    virtual ~FEString();
    virtual FEObject *Clone(bool);
    void SetLabel(const char *);
    static FEStringLabelCallback *pLabelCallback;
    char *label;              // +0x58
    long labelHash;           // +0x5c
    FEWideString text;        // +0x60
    unsigned long unknown_68; // +0x68
    unsigned long unknown_6c; // +0x6c
    unsigned long unknown_70; // +0x70
};
#ifdef GAME_WHOLE_FILE
inline FEString::~FEString() {
    if (label) delete[] label;
}
inline FEObject *FEString::Clone(bool deep) {
    return new ("source/FEngine/FEString.h:98") FEString(*this, deep);
}
#endif
#endif
