#ifndef MOH_CHOREO_CONTEXT_H
#define MOH_CHOREO_CONTEXT_H
#include "CharacterTasks.h"

namespace EALA {
namespace Character {

// The original ChoreoContext statics have private namespace-qualified names.
extern unsigned int choreoStackCount
    __asm__("_Q251_GLOBAL_.N.source_Character_Choreographer.cppMLaaaa13ChoreoContext.m_uChoreoStackCount");
extern Choreographer *choreoStack[32]
    __asm__("_Q251_GLOBAL_.N.source_Character_Choreographer.cppMLaaaa13ChoreoContext.m_pChoreoStack");

// Keep this choreographer current until all temporary references have been released.
struct ChoreoContext {
    ChoreoContext(Choreographer *self) { choreoStack[choreoStackCount++] = self; }
    ~ChoreoContext() { --choreoStackCount; }
};

} // namespace Character
} // namespace EALA
#endif
