// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "Compartment.h"
#include "StartupPool.h"
#include "StartupStorage.h"

// The four slots have a 304-byte stride. The class view ends at 300.
struct CompartmentSlot { unsigned char bytes[304]; };
static CompartmentSlot g_cmpStorage[4] __attribute__((aligned(16)));
extern StartupPool<CompartmentSlot> g_cmpFactory;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        CompartmentSlot *slot = g_cmpStorage;
        int remaining = 3;
        do {
            new (StartupStorage(slot->bytes)) CCompartment;
            ++slot;
        } while (remaining-- != 0);
        g_cmpFactory.Init(4, g_cmpStorage);
    }
}
