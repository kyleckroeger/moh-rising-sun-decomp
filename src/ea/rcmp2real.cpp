// RCMP_SYSTEM::SetREALDefaults: route RCMP's allocation through the REAL memory manager.
#include "Rcmp.h"
#include "EACore.h"

namespace RCMP {
void RCMP_SYSTEM::SetREALDefaults() {
    allocate = MEM_allocalign;
    release = MEM_free;
    field8 = 0;
}
}
