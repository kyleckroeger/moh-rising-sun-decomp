// AI-assisted reconstruction from GR8E69. See docs/Observers.md.
#include "TargetTypes.h"
class CLight;
extern template void WeakPtr<CLight, 8>::HandleEvent(ISubject *, ESubjectEvent);
inline template class WeakPtr<CLight, 8>;
