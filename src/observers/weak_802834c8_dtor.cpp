// AI-assisted reconstruction from GR8E69. See docs/Observers.md.
#include "TargetTypes.h"
class CPlayerObject;
extern template void WeakPtr<CPlayerObject, 8>::HandleEvent(ISubject *, ESubjectEvent);
inline template class WeakPtr<CPlayerObject, 8>;
