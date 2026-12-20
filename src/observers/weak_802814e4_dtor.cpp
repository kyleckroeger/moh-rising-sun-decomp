// AI-assisted reconstruction from GR8E69. See docs/Observers.md.
#include "TargetTypes.h"
class CSoldierObject;
extern template void WeakPtr<CSoldierObject, 8>::HandleEvent(ISubject *, ESubjectEvent);
inline template class WeakPtr<CSoldierObject, 8>;
