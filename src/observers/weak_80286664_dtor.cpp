// AI-assisted reconstruction from GR8E69. See docs/Observers.md.
#include "TargetTypes.h"
class BSGO_Basic;
extern template void WeakPtr<BSGO_Basic, 8>::HandleEvent(ISubject *, ESubjectEvent);
inline template class WeakPtr<BSGO_Basic, 8>;
