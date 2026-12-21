// AI-assisted GR8E69 reconstruction. Compared with the CC0-1.0 Frontline
// world_object_dtor.cpp by kyleckroeger and contributors. See docs/SceneObjects.md.
#include "WorldConstruction.h"
#include "GameSettings.h"

extern "C" void *DWI_alloc(const char *, int, int);
int TLT_IsCompartmentReady();
void TLT_InitCompartment();
int GetVisualSizeFromIndex(int);
int GetCollisionSizeFromIndex(int);
int GetRTCSizeFromIndex(int);

static const char archiveLabel[] __attribute__((section(".rodata.archive"), aligned(4))) =
    "source/object/world_object.cpp:386";

inline void CWorldObject::Pool::Init(int blockSize, int count, void *buffer) {
    storage = buffer ? (char *)buffer : (char *)dwi::AllocateWorldStorage(blockSize * count);
    freeList = 0;
    size = blockSize;
    capacity = count;
    used = 0;
    owned = !buffer;
    while (count > 0) {
        --count;
        *(void **)(storage + size * count) = freeList;
        freeList = (void **)(storage + size * count);
    }
}

CWorldObject::CWorldObject()
    : field_18(0), field_1c(0), lowX(0), highX(0), lowY(0), highY(0), field_30(0), field_34(0), volume(8),
      drawEnabled(1), field_134(0), sharedLoaded(0) {
    void ***slot = borrowedBlocks;
    for (int i = 0; i < 4; ++i) *slot++ = 0;
    compartments.reserve(4);
    requests.reserve(5);
    if (!TLT_IsCompartmentReady()) TLT_InitCompartment();

    int count = 0;
    int runtimeSize = 0;
    int loadSize = 0;
    int archiveSize = 0;
    int visual;
    for (int index = 0; (visual = GetVisualSizeFromIndex(index)) >= 0; ++index) {
        int collision = GetCollisionSizeFromIndex(index);
        int rtc = GetRTCSizeFromIndex(index);
        if (rtc > archiveSize) archiveSize = rtc;
        int extra = collision;
        if (rtc > collision) extra = rtc;
        int load = visual + extra;
        if (load > loadSize) loadSize = load;
        load = visual + collision;
        if (load > runtimeSize) runtimeSize = load;
        ++count;
    }
    if (count > 4) count = 4;
    if (count * (loadSize - runtimeSize) > archiveSize) {
        m_sCompartmentSize = runtimeSize;
        archiveBuffer = (char *)DWI_alloc(archiveLabel, archiveSize, 1024);
    } else {
        m_sCompartmentSize = loadSize;
        archiveBuffer = 0;
    }
    bool special = false;
    if (g_GameSettings.profile->saveData.mission == 1) special = g_GameSettings.profile->saveData.level == 16;
    if (!special && m_sCompartmentSize < 1210000)
        m_sCompartmentSize = 1210000;
    m_sCompartmentSize += 144;
    pool.Init(m_sCompartmentSize, count);
}

inline ISceneNode::~ISceneNode() {}

CWorldObject::~CWorldObject() {
    ReleaseAll();
    if (archiveBuffer) DWI_free(archiveBuffer);
}
