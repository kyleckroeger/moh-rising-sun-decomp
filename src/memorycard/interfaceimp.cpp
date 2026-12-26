// AI-assisted reconstruction from GR8E69 interfaceimp.cpp of the memory-card library: what every platform's interface has; see docs/research/card-interface-lifecycle.md.
#include "RealmcInterfaceImp.h"
namespace Realmc {
Interface *gInterface = 0;

InterfaceImp::InterfaceImp(const ConfigSettings &config) {
    settings = config;
    references = 1;
    memset(mutex, 0, sizeof(mutex));
    MUTEX_create(mutex);
}
InterfaceImp::~InterfaceImp() { MUTEX_destroy(mutex); }

int InterfaceImp::AddRef() { return ++references; }
int InterfaceImp::Release() {
    ClearTask();
    references--;
    if (!references) {
        if (this == gInterface) gInterface = 0;
        delete this;
    }
    return references;
}
} // namespace Realmc
