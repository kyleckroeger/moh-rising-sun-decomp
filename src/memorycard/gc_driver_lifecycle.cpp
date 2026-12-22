// AI-assisted reconstruction; see docs/research/card-support.md.
#include "RealmcDriverLifecycle.h"
extern "C" void CARDInit();
namespace Realmc {
GCDriver::GCDriver(const ConfigSettings *settings) {
    sectorSize = MEMCARD_SECTOR_SIZE;
    config = settings;
    mMounted = 0;
    mIsCardPresent = 0;
    workArea = settings->memAlloc("GC Memcard Wrk", 0xa000, 32, 0, 0);
    buffer = settings->memAlloc("GC Memcard I/O", sectorSize, 32, 0, 0);
    CARDInit();
}
GCDriver::~GCDriver() {
    config->memFree(workArea);
    config->memFree(buffer);
}
}
