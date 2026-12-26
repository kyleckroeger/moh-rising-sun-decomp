// FEng's model object. Only the label of its inline Clone survives in the image, in FETypeLib.cpp's strings, so the
// class name follows the header's and the shape follows FEMovie's and FEImage's. Members of its own are unknown.
#ifndef GAME_FEMODEL_H
#define GAME_FEMODEL_H
#pragma interface
#include "FEObject.h"

class FEModel : public FEObject {
  public:
    FEModel(const FEModel &source, bool deep) : FEObject(source, deep) {}
    virtual FEObject *Clone(bool);
};
#ifdef GAME_WHOLE_FILE
inline FEObject *FEModel::Clone(bool deep) {
    return new ("source/FEngine/FEModel.h:37") FEModel(*this, deep);
}
#endif
#endif
