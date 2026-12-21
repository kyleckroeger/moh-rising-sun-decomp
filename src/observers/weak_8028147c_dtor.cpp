// AI-assisted reconstruction from GR8E69. See docs/Observers.md.
#include "TargetTypes.h"
namespace EALA {
namespace Character {
class Task;
}
} // namespace EALA
extern template void WeakPtr<EALA::Character::Task, 8>::HandleEvent(ISubject *, ESubjectEvent);
inline template class WeakPtr<EALA::Character::Task, 8>;
