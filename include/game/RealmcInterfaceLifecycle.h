// Scoped lifecycle view; see docs/research/card-interface-lifecycle.md.
#ifndef GAME_REALMC_INTERFACE_LIFECYCLE_H
#define GAME_REALMC_INTERFACE_LIFECYCLE_H
#include "RealmcBaseInterface.h"
#include "RealmcLocale.h"
namespace Realmc {
struct ConfigSettings {
    void *(*memAlloc)(const char *, int, int, int, int);
    void (*memFree)(void *);
    void *(*sizeAlloc)(const char *, int, int, int, int);
    void (*sizeFree)(void *, int);
    ConfigSettings() : memAlloc(0), memFree(0), sizeAlloc(0), sizeFree(0) {}
};
void FreeMemSize(void *, int);
class InterfaceImp : public BaseInterface {
public:
    ConfigSettings settings;
    Locale locale;
    int references;
    unsigned char mutex[28];
    virtual int AddRef();
    virtual int Release();
    InterfaceImp(const ConfigSettings &);
    virtual ~InterfaceImp();
    virtual void Mount() = 0;
    virtual void Unmount() = 0;
    virtual void ClearTask() = 0;
    static void operator delete(void *p, unsigned int size) { FreeMemSize(p, size); }
};
}
#endif
