// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"

struct SymbolPoolStorage {
    unsigned char bytes[20];
};
extern "C" void constructPool(void *) __asm__("__Q24EAGL10SymbolPool");
extern "C" void destroyPool(void *, int) __asm__("_._Q24EAGL10SymbolPool");
extern "C" void destroyConsPool(void *, int) __asm__("_._Q24EAGL15ConstructorPool");
extern "C" void destroyRuntimePool(void *, int) __asm__("_._Q24EAGL27RuntimeAllocConstructorPool");
struct ConstructorPools {
    SymbolPoolStorage pools[2];
    void initialize() {
        constructPool(&pools[0]);
        constructPool(&pools[1]);
    }
};
extern SymbolPoolStorage symbolPool __asm__("_Q24EAGL13DynamicLoader.gSymbolPool");
extern ConstructorPools consPool __asm__("_Q24EAGL13DynamicLoader.gConsPool");
extern ConstructorPools runtimePool __asm__("_Q24EAGL13DynamicLoader.gRuntimeAllocConsPool");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority != 65535)
        return;
    if (start) {
        constructPool(&symbolPool);
        consPool.initialize();
        runtimePool.initialize();
    } else {
        destroyRuntimePool(&runtimePool, 2);
        destroyConsPool(&consPool, 2);
        destroyPool(&symbolPool, 2);
    }
}
