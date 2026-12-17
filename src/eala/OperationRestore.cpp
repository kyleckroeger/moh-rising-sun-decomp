// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterOperation.h"
#include "PlacementNew.h"

// Only the restore slot is needed for these instantiations.
class IRegisterSerializable {
  public:
    virtual void Restore(Serializable *) = 0;
};

template <class T>
class RegisterSerializable : public IRegisterSerializable {
  public:
    virtual void Restore(Serializable *object);
};

template <class T>
void RegisterSerializable<T>::Restore(Serializable *object) {
    new (object) T(Serializable::NoInit());
}

using namespace EALA::Character;
template class RegisterSerializable<TurnOperand>;
template class RegisterSerializable<MatrixBlendOperand>;
template class RegisterSerializable<WeightedOperand>;
template class RegisterSerializable<SimpleOperand>;
template class RegisterSerializable<AuthoredTransitionOperator>;
template class RegisterSerializable<ScriptOperator>;
template class RegisterSerializable<TurnOperator>;
template class RegisterSerializable<LinearBlendOperator>;
template class RegisterSerializable<MatrixBlendOperator>;
template class RegisterSerializable<SelectionOperator>;
template class RegisterSerializable<RandomOperator>;
template class RegisterSerializable<SequenceOperator>;
template class RegisterSerializable<CompoundOperation>;
template class RegisterSerializable<TransitionOperation>;
template class RegisterSerializable<MessageOperation>;
template class RegisterSerializable<AnimationOperation>;
