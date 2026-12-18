// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#pragma implementation "CharacterOperation.h"
#include "profile.h"
#include "CharacterOperation.h"
extern "C" void free(void *);

namespace EALA {
namespace Character {

inline Operation::Operator::~Operator() {}
inline Operation::Operand::~Operand() {
    DeleteOperation();
}

inline OwnedSerializedString::~OwnedSerializedString() {
    if (text)
        free(text);
    text = 0;
    length = 0;
}

} // namespace Character
} // namespace EALA
