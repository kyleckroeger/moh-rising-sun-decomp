// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "profile.h"
#include "RegisterSerializable.h"
#include "StartupStorage.h"
#include <string.h>

using namespace EALA::Character;

// Same NoInit bodies as the separately compiled OperationInlines.cpp.
namespace EALA {
namespace Character {
inline AnimationOperation::AnimationOperation(const Serializable::NoInit &) {}
inline MessageOperation::MessageOperation(const Serializable::NoInit &) {}
inline TransitionOperation::TransitionOperation(const Serializable::NoInit &) {}
inline CompoundOperation::CompoundOperation(const Serializable::NoInit &) {}
inline SequenceOperator::SequenceOperator(const Serializable::NoInit &) {}
inline RandomOperator::RandomOperator(const Serializable::NoInit &) {}
inline SelectionOperator::SelectionOperator(const Serializable::NoInit &) {}
inline MatrixBlendOperator::MatrixBlendOperator(const Serializable::NoInit &) {}
inline LinearBlendOperator::LinearBlendOperator(const Serializable::NoInit &) {}
inline TurnOperator::TurnOperator(const Serializable::NoInit &) {}
inline ScriptOperator::ScriptOperator(const Serializable::NoInit &) {}
inline AuthoredTransitionOperator::AuthoredTransitionOperator(const Serializable::NoInit &) {}
inline SimpleOperand::SimpleOperand(const Serializable::NoInit &) {}
inline WeightedOperand::WeightedOperand(const Serializable::NoInit &) {}
inline MatrixBlendOperand::MatrixBlendOperand(const Serializable::NoInit &) {}
inline TurnOperand::TurnOperand(const Serializable::NoInit &) {}
} // namespace Character
} // namespace EALA

extern RegisterSerializable<AnimationOperation> g_registerAnimationOperation;
extern RegisterSerializable<MessageOperation> g_registerMessageOperation;
extern RegisterSerializable<TransitionOperation> g_registerTransitionOperation;
extern RegisterSerializable<CompoundOperation> g_registerCompoundOperation;
extern RegisterSerializable<SequenceOperator> g_registerSequenceOperator;
extern RegisterSerializable<RandomOperator> g_registerRandomOperator;
extern RegisterSerializable<SelectionOperator> g_registerSelectionOperator;
extern RegisterSerializable<MatrixBlendOperator> g_registerMatrixBlendOperator;
extern RegisterSerializable<LinearBlendOperator> g_registerLinearBlendOperator;
extern RegisterSerializable<TurnOperator> g_registerTurnOperator;
extern RegisterSerializable<ScriptOperator> g_registerScriptOperator;
extern RegisterSerializable<AuthoredTransitionOperator> g_registerAuthoredTransitionOperator;
extern RegisterSerializable<SimpleOperand> g_registerSimpleOperand;
extern RegisterSerializable<WeightedOperand> g_registerWeightedOperand;
extern RegisterSerializable<MatrixBlendOperand> g_registerMatrixBlendOperand;
extern RegisterSerializable<TurnOperand> g_registerTurnOperand;

template <class T>
inline void registerType(RegisterSerializable<T> &registration) {
    new (StartupStorage(registration)) RegisterSerializable<T>;
    unsigned int words[sizeof(T) / sizeof(unsigned int)];
    memset(words, 0, sizeof(T));
    Serializable::NoInit tag = {0};
    new (StartupStorage(words)) T(tag);
    T *sample = reinterpret_cast<T *>(words);
    IRegisterSerializable::Register(sample->ClassName(), &registration);
}

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        registerType(g_registerAnimationOperation);
        registerType(g_registerMessageOperation);
        registerType(g_registerTransitionOperation);
        registerType(g_registerCompoundOperation);
        registerType(g_registerSequenceOperator);
        registerType(g_registerRandomOperator);
        registerType(g_registerSelectionOperator);
        registerType(g_registerMatrixBlendOperator);
        registerType(g_registerLinearBlendOperator);
        registerType(g_registerTurnOperator);
        registerType(g_registerScriptOperator);
        registerType(g_registerAuthoredTransitionOperator);
        registerType(g_registerSimpleOperand);
        registerType(g_registerWeightedOperand);
        registerType(g_registerMatrixBlendOperand);
        registerType(g_registerTurnOperand);
    }
}
