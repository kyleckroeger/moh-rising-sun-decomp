// AI-assisted reconstruction from GR8E69; see docs/SceneObjects.md. CWorldObject: the level, a node that owns the loaded
// compartments and streams others in. Method names, parameter types, the static members and SRequest come from the
// symbols, the slot order from the table at 0x802e5c30; member names are descriptive.
#ifndef GAME_WORLD_OBJECT_H
#define GAME_WORLD_OBJECT_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "SceneNode.h"
#include "DwiList.h"
#include "Toilet.h"
#include "WorldVolume.h"
class CExplosion;
class CCompartment;
extern "C" void *DWI_alloc(const char *, int, int);

// The head of a compartment's CPT or CDB file; only the size is read here.
struct WorldChunkHeader {
    int field_00;
    int size;
};

class CWorldObject : public ISceneNode {
  public:
    struct SAcquireSet {
        int compartments[4];
    };
    // One compartment being loaded; ServiceDataStreamer steps through its states.
    struct SRequest {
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
        static void *operator new(unsigned int, void *storage) { return storage; }
    };
    typedef dwi::list<CCompartment *> CompartmentList;
    typedef dwi::list<SRequest> RequestList;

    static void *operator new(unsigned int size, const char *label) { return DWI_alloc(label, size, 1024); }
    CWorldObject();
    virtual ~CWorldObject();
    virtual void BeginUpdate(float);
    virtual void Draw(CDrawContext &);
    virtual IVolume *GetLocalBoundingVolume(ISceneNode::EVolumeType) const;
    virtual IVolume *GetWorldBoundingVolume(ISceneNode::EVolumeType) const;
    virtual int IsVisible(CDrawContext &) const;
    virtual unsigned int IsDrawEnabled() const;
    virtual EClsnId GetCollisionId() const;
    virtual void HandleBulletCollision(CBullet *, const CCollision &);
    virtual CWorldObject *AsWorldObject() { return this; }
    virtual const CWorldObject *AsWorldObject() const { return this; }
    void Acquire(const SAcquireSet &, bool, bool);
    void ReleaseAll();
    // Lends up to four compartment-sized blocks, and takes them back.
    void *Borrow(int &);
    void Return();
    void StartLoadingCompartment(int);
    void CancelRequest(SRequest &);
    void CancelRequestImmediately(dwi::list_iter<SRequest>);
    void ServiceDataStreamer(float);
    CCompartment *GetCompartment(int);
    void DrawShadows(CDrawContext &);
    void HandleExplosion(const CExplosion &);
    static void (*GetCptFilename)(int, char *, int);
    static void (*GetCdbFilename)(int, char *, int);
    static void (*GetRtcFilename)(int, char *, int);
    static int m_sCompartmentSize;

    // The compartments' storage: equal blocks, the free ones chained through their first word. Frontline has it as
    // dwi::CMemFactory.
    struct BlockPool {
        char *storage;
        void **freeList; // +0x04
        int size;        // +0x08
        int capacity;    // +0x0c
        int used;        // +0x10
        int owned;       // +0x14
        BlockPool() : storage(0), freeList(0), size(0), capacity(0), used(0), owned(0) {}
        ~BlockPool() {
            if (owned) DWI_free(storage);
            storage = 0;
            freeList = 0;
            size = 0;
            capacity = 0;
            used = 0;
        }
        void Init(int blockSize, int count, void *buffer = 0);
        void **Take() {
            void **block = freeList;
            freeList = (void **)*block;
            used++;
            return block;
        }
        void Give(void **block) {
            used--;
            *block = freeList;
            freeList = block;
        }
    };
    BlockPool blockPool;          // +0x38
    CompartmentList compartments; // +0x50
    RequestList requests;         // +0x70
    CWorldVolume volume;          // +0xd0; returned for every volume type.
    unsigned char unknown_124[0x60 - sizeof(CWorldVolume)];
    unsigned int drawEnabled;     // +0x130
    int field_134;
    float progress;               // +0x138, numerator used by the foreground worker.
    int compartmentCount;         // +0x13c, scaled by three. Name inferred.
    int sharedLoaded;             // +0x140
    char *archiveBuffer;          // +0x144, optional separate RTC storage.
    void **borrowedBlocks[4];     // +0x148; what Borrow took, cleared by Return.
    unsigned char unknown_158[8]; // Gameloop_LoadLevel allocates 0x160 bytes.
};
typedef char WorldRequestSizeCheck[sizeof(CWorldObject::SRequest) == 68 ? 1 : -1];
typedef char WorldObjectSizeCheck[sizeof(CWorldObject) == 0x160 ? 1 : -1];

namespace dwi {
template <> inline void list_node<CWorldObject::SRequest>::DestroyValue() { data.~SRequest(); }
template <> inline void list_node<CWorldObject::SRequest>::CopyValue(const CWorldObject::SRequest &value) {
    new (&data) CWorldObject::SRequest(value);
}
}
#endif
