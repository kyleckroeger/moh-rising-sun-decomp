// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "profile.h"
#include "RegisterSerializable.h"
#include "StartupStorage.h"
#include "PartitionNodes.h"
#include "Compartment.h"
#include "LightCache.h"
#include <string.h>

static unsigned char g_GlobalCpt[304] __attribute__((aligned(16)));
extern RegisterSerializable<PartitionNode> g_registerPartitionNode;
extern RegisterSerializable<BranchNode> g_registerBranchNode;
extern RegisterSerializable<LeafNode> g_registerLeafNode;

extern CVector3 g_Scale;
// The last stores bind 32 four-byte slots. Their payload type is unknown.
struct ProjectorStorage {
    void **data;
    int field04, field08, capacity, field10, field14;
};
extern ProjectorStorage g_Projectors;
extern void *g_ProjectorMem[32];

template <class T>
inline void registerType(RegisterSerializable<T> &registration) {
    new (StartupStorage(registration)) RegisterSerializable<T>;
    unsigned int words[sizeof(T) / sizeof(unsigned int)];
    memset(words, 0, sizeof(T));
    Serializable::NoInit tag = {0};
    new (StartupStorage(words)) T(tag);
    T *sample = reinterpret_cast<T *>(words);
    IRegisterSerializable::Register(sample->ClassName(), &registration);
}

struct LightSlots {
    CLightCache::Slot slots[4];
    LightSlots() {}
};
typedef char LightSlotWidth[sizeof(LightSlots) == 2176 ? 1 : -1];

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_GlobalCpt)) CCompartment;
        registerType(g_registerPartitionNode);
        registerType(g_registerBranchNode);
        registerType(g_registerLeafNode);

        new (StartupStorage(CLightCache::ms_CompartmentLights)) CLightCache::CLightBlock;
        new (StartupStorage(CLightCache::ms_slots)) LightSlots;

        g_Scale.Set(256.0f, 256.0f, 256.0f);
        g_Scale.w = 1.0f;
        g_Projectors.data = g_ProjectorMem;
        g_Projectors.field04 = 0;
        g_Projectors.field08 = 0;
        g_Projectors.capacity = 32;
        g_Projectors.field10 = 0;
        g_Projectors.field14 = -1;
    }
}

GAME_STARTUP("_12CCompartment.ms_pProjector");
