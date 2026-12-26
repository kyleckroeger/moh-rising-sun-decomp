// AI-assisted reconstruction from GR8E69. See docs/Loading.md and docs/Animation.md.
#ifndef GAME_REGISTER_SERIALIZABLE_H
#define GAME_REGISTER_SERIALIZABLE_H

#include "CharacterOperation.h"
#include "SerializeInput.h"
#include "PlacementNew.h"
#include <string.h>

template <class T>
class RegisterSerializable : public IRegisterSerializable {
  public:
#ifdef GAME_WHOLE_FILE
    // Registers the class under its name, read from a zeroed sample that no constructor has initialized.
    RegisterSerializable() {
        unsigned int words[sizeof(T) / sizeof(unsigned int)];
        memset(words, 0, sizeof(T));
        T *sample = new (words) T(Serializable::NoInit());
        IRegisterSerializable::Register(sample->ClassName(), this);
    }
#endif
    virtual void Restore(Serializable *object);
};

template <class T>
void RegisterSerializable<T>::Restore(Serializable *object) {
    new (object) T(Serializable::NoInit());
}
#endif
