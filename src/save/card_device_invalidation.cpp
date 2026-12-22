// AI-assisted partial reconstruction; see docs/research/broad-source-sweep.md.
#include "MemoryCardDevice.h"
void CMCDevice::Cache(bool inserted) {
    justInserted = inserted;
    g_hMemoryCard->Cache((CMemoryCard::Device *)this);
}
