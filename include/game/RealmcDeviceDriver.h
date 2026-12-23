// Scoped base-class view; see docs/research/card-support.md.
#ifndef GAME_REALMC_DEVICE_DRIVER_H
#define GAME_REALMC_DEVICE_DRIVER_H
#pragma interface
namespace Realmc {
void FreeMemSize(void *, int);
class DeviceDriver {
public:
    static void operator delete(void *p, unsigned int size) { FreeMemSize(p, size); }
    virtual ~DeviceDriver() {}
};
}
#endif
