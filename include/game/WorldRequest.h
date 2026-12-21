// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#ifndef GAME_WORLD_REQUEST_H
#define GAME_WORLD_REQUEST_H
#include "WorldObject.h"
#include "DwiList.h"
#include "Compartment.h"
#include "Toilet.h"

// Only the size field at +4 is used by the CPT and CDB read callbacks.
struct WorldChunkHeader {
    int field_00;
    int size;
};

struct CWorldObject::SRequest {
    int index;       // +0x00
    int state;       // +0x04
    int file;        // +0x08
    int operation;   // +0x0c
    int reuseBlock;  // +0x10, reuse a pending compartment block.
    int cancelled;   // +0x14
    void **block;    // +0x18
    char *cursor;    // +0x1c
    char *afterCpt;  // +0x20, saved cursor before loading the RTC.
    int position;    // +0x24
    CCompartment *compartment; // +0x28
    WorldChunkHeader *cpt; // +0x2c
    WorldChunkHeader *cdb; // +0x30
    CRtcFile rtc;          // +0x34
};

namespace dwi {
typedef CWorldObject::SRequest WorldRequest;
template <> inline void list_node<WorldRequest>::DestroyValue() {
    data.WorldRequest::~WorldRequest();
}
template <> inline void list_node<WorldRequest>::CopyValue(const WorldRequest &value) {
    new (&data) WorldRequest(value);
}
} // namespace dwi

typedef dwi::list<CWorldObject::SRequest> WorldRequests;

// The existing streaming count is the first word of the request list.
inline WorldRequests &Requests(CWorldObject *world) {
    return *(WorldRequests *)&world->streaming;
}

typedef dwi::list<CCompartment *> WorldCompartments;

// The list at +0x50 has its sentinel at +0x60. This view also exposes
// the pool fields needed by erase and clear.
inline WorldCompartments &Compartments(CWorldObject *world) {
    return *(WorldCompartments *)((char *)world + 0x50);
}

// Scoped view of the original 20-byte g_cmpFactory.
struct CompartmentFactory {
    void *storage;
    void **freeList;
    int capacity;
    int used;
    int owned;

    void Release(CCompartment *compartment) {
        used--;
        compartment->~CCompartment();
        void **block = (void **)compartment;
        *block = freeList;
        freeList = block;
    }
};
extern CompartmentFactory g_cmpFactory;

static inline WorldCompartments::iterator FindCompartment(WorldCompartments::iterator first,
                                                         WorldCompartments::iterator last,
                                                         CCompartment *const &value) {
    WorldCompartments::iterator pos = first;
    for (; pos != last; ++pos) {
        if (*pos == value)
            break;
    }
    return pos;
}

static inline char *ArchiveBuffer(const CRtcFile &file) {
    if (file.dearchived && file.needsDearchive)
        return (char *)file.archive;
    return 0;
}

void ReadChunkCallbackCPT(int, int, void *);
void ReadChunkCallbackRTC(int, int, void *);
void ReadChunkCallbackCDB(int, int, void *);

extern "C" {
int FILESYS_open(const char *, int, int, void *);
int FILESYS_completeop(int);
void FILESYS_callbackop(int, void (*)(int, int, void *));
int FILESYS_read(int, int, void *, int, int, void *);
int FILESYS_close(int, int, void *);
int FILESYS_waitop(int);
bool FILESYS_closesync(int, int);
int FILESYS_opstatus(int);
void FILESYS_cancelop(int);
int FILESYS_atomic(int (*)(int, void *), int, int, void *);
}

#endif
