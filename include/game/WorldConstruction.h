// AI-assisted constructor-only GR8E69 view. See docs/SceneObjects.md.
#ifndef GAME_WORLD_CONSTRUCTION_H
#define GAME_WORLD_CONSTRUCTION_H
#pragma interface
#include "SceneNode.h"
#include "WorldVolume.h"

// Scoped to list construction. Copying a request drops the archive pointer.
// The constructor alone does not establish other CRtcFile copy contexts.
class CRtcFile {
  public:
    void *archive;
    int dearchived, needsDearchive;
    void (*freeFunction)(void *);
    CRtcFile() : archive(0), dearchived(0), needsDearchive(0), freeFunction(0) {}
    CRtcFile(const CRtcFile &other)
        : archive(0), dearchived(other.dearchived), needsDearchive(other.needsDearchive),
          freeFunction(other.freeFunction) {}
    ~CRtcFile();
};

class CCompartment;
class CWorldObject : public ISceneNode {
  public:
    CWorldObject();
    virtual ~CWorldObject();
    void ReleaseAll();
    virtual void BeginUpdate(float);
    static int m_sCompartmentSize;

    // The first 13 words of WorldRequest.h's record have no default
    // initializer. Only the RTC member has a lifetime of its own here.
    struct SRequest {
        int index, state, file, operation, reuseBlock, cancelled;
        void **block;
        char *cursor, *afterCpt;
        int position;
        CCompartment *compartment;
        void *cpt, *cdb;
        CRtcFile rtc;
    };

    struct Pool {
        char *storage;
        void **freeList;
        int size, capacity, used, owned;
        Pool() : storage(0), freeList(0), size(0), capacity(0), used(0), owned(0) {}
        ~Pool() {
            if (owned) DWI_free(storage);
            storage = 0;
            freeList = 0;
            size = 0;
            capacity = 0;
            used = 0;
        }
        void Init(int blockSize, int count, void *buffer = 0);
    };
    int field_18, field_1c;
    void *lowX, *highX, *lowY, *highY;
    int field_30, field_34;
    Pool pool;
    dwi::list<CCompartment *> compartments;
    dwi::list<SRequest> requests;
    CWorldVolume volume;
    unsigned char unknown_124[0x60 - sizeof(CWorldVolume)];
    int drawEnabled, field_134;
    float progress;
    int compartmentCount, sharedLoaded;
    char *archiveBuffer;
    void **borrowedBlocks[4];
};

namespace dwi {
// Both lists and the block pool use the same allocator label in this file.
// Keep that sharing local to these two list specializations.
inline void *AllocateWorldStorage(unsigned int bytes) {
    return DWI_allocalign("source/tl/dwi_memory.h:56", bytes, 16, 1024);
}

template <> inline list_node<CCompartment *> *list<CCompartment *>::AllocateNodes(int size) {
    return (list_node<CCompartment *> *)AllocateWorldStorage(size * sizeof(list_node<CCompartment *>));
}
typedef CWorldObject::SRequest WorldRequest;
template <> inline list_node<WorldRequest> *list<WorldRequest>::AllocateNodes(int size) {
    return (list_node<WorldRequest> *)AllocateWorldStorage(size * sizeof(list_node<WorldRequest>));
}

template <> inline void list_node<CWorldObject::SRequest>::DestroyValue() {
    data.~SRequest();
}
template <> inline void list_node<CWorldObject::SRequest>::CopyValue(const CWorldObject::SRequest &value) {
    new (&data) CWorldObject::SRequest(value);
}
}

typedef char WorldRequestSizeCheck[sizeof(CWorldObject::SRequest) == 68 ? 1 : -1];
typedef char WorldConstructionSizeCheck[sizeof(CWorldObject) == 0x158 ? 1 : -1];
#endif
