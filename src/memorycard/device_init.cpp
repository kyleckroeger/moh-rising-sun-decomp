// AI-assisted reconstruction; see docs/research/card-interface-lifecycle.md.
#include "MemoryCardDeviceLifecycle.h"
// The destructor is inline here, as in the original; device_destructor.cpp has the separate copy.
inline CMCDevice::~CMCDevice() {}

void CMCDevice::Init(Realmc::Interface *p) {
    for (unsigned int i=0;i<2;i++) gs_cards[i]=CMCDevice(p,i>>1,i&1);
}
