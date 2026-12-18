// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterTask.h"

namespace EALA {
namespace Character {

Operation::~Operation() {}
unsigned int Operation::GetDefaultPose() { return 0; }
bool Operation::IsAuthoredTransition(unsigned int, unsigned int) { return false; }
} // namespace Character
} // namespace EALA
