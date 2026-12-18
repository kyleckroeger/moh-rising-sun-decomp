// AI-assisted reconstruction from GR8E69. See docs/Loading.md and docs/Animation.md.
#ifndef GAME_REGISTER_SERIALIZABLE_H
#define GAME_REGISTER_SERIALIZABLE_H

#include "SerializeInput.h"
#include "PlacementNew.h"

template <class T>
class RegisterSerializable : public IRegisterSerializable {
  public:
    virtual void Restore(Serializable *object);
};

template <class T>
void RegisterSerializable<T>::Restore(Serializable *object) {
    new (object) T(Serializable::NoInit());
}
#endif
