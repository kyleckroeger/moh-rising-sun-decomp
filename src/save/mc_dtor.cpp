// AI-assisted GR8E69 reconstruction. See docs/research/frontline-review.md.
#include "MemoryCard.h"

extern void *g_pTextDatabase, *g_pMiscTextDatabase;
extern "C" int MEM_free(void *);

namespace EALA {
inline Resource::~Resource() {}
}

CMemoryCard::~CMemoryCard() {
    MEM_free(g_pTextDatabase);
    MEM_free(g_pMiscTextDatabase);
}
