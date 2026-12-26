// AI-assisted reconstruction from GR8E69. See docs/Frontend.md. The header name follows the source file's.
#ifndef GAME_FEMOVIE_H
#define GAME_FEMOVIE_H
#pragma interface
#include "FEObject.h"

class FEMovie : public FEObject {
  public:
    FEMovie(unsigned long objectType) : unknown_58(0) { type = objectType; }
    FEMovie(const FEMovie &source, bool deep) : FEObject(source, deep) {
        unknown_58 = source.unknown_58;
    }
    virtual ~FEMovie();
    virtual FEObject *Clone(bool);
    unsigned long unknown_58; // +0x58
};
#ifdef GAME_WHOLE_FILE
inline FEMovie::~FEMovie() {}
inline FEObject *FEMovie::Clone(bool deep) {
    return new ("source/FEngine/FEMovie.h:34") FEMovie(*this, deep);
}
#endif
#endif
