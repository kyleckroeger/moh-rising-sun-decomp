// AI-assisted GR8E69 reconstruction. See docs/Memory.md.
#include "CardHandle.h"
#include "MemoryCardGC.h"

CardHandle CMemoryCard::Alloc() {
    return CardHandle(new CMemoryCardGC);
}
