// AI-assisted reconstruction; see docs/research/card-interface-lifecycle.md.
#include "RealmcInterfaceLifecycle.h"
extern "C" void *memset(void *, int, unsigned int);
extern "C" int MUTEX_create(void *);
extern "C" int MUTEX_destroy(void *);
namespace Realmc {
InterfaceImp::InterfaceImp(const ConfigSettings &config) {
    settings = config;
    references = 1;
    memset(mutex, 0, sizeof(mutex));
    MUTEX_create(mutex);
}
InterfaceImp::~InterfaceImp() { MUTEX_destroy(mutex); }
}
