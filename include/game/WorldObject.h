// AI-assisted scoped reconstruction from GR8E69; see docs/Script.md.
#ifndef GAME_WORLD_OBJECT_H
#define GAME_WORLD_OBJECT_H

#include "SceneNode.h"
// Scoped view of the world (compartment) object held by CScene at +0x18.
class CExplosion;
class IVolume;
class CCompartment;
// A sorted bound entry; only the key at +8 is established.
struct CWorldBound {
    unsigned char unknown_0[8];
    float key;
};
extern "C" void *DWI_alloc(const char *, int, int);
class CWorldObject {
  public:
    // Sixteen-byte compartment request; the four entries are sign-extended shorts.
    struct SAcquireSet {
        int compartments[4];
    };
    // The compartment list at +0x60 embeds its end node. Names are descriptive.
    struct CompartmentNode {
        CompartmentNode *previous;
        CompartmentNode *next; // +0x04
        CCompartment *compartment; // +0x08
    };
    class CompartmentIterator {
      public:
        CompartmentNode *node;
        CompartmentIterator(CompartmentNode *n) : node(n) {}
        CompartmentIterator(const CompartmentIterator &other) : node(other.node) {}
        bool operator!=(const CompartmentIterator &other) const { return node != other.node; }
        void operator++() { node = node->next; }
        CCompartment *operator*() const { return node->compartment; }
    };
    CompartmentIterator BeginCompartments() { return CompartmentIterator(compartments.next); }
    CompartmentIterator EndCompartments() { return CompartmentIterator(&compartments); }
    static void *operator new(unsigned int size, const char *label) { return DWI_alloc(label, size, 1024); }
    CWorldObject();
    static void (*GetCptFilename)(int, char *, int);
    static void (*GetRtcFilename)(int, char *, int);
    static void (*GetCdbFilename)(int, char *, int);
    struct SRequest;
    void CancelRequest(SRequest &);
    void CancelRequestImmediately(dwi::list_iter<SRequest>);
    void StartLoadingCompartment(int);
    void ReleaseAll();
    void Acquire(const SAcquireSet &, bool, bool);
    void *Borrow(int &);
    void Return();
    static int m_sCompartmentSize;
    CCompartment *GetCompartment(int);
    void DrawShadows(CDrawContext &);
    void Draw(CDrawContext &);
    void BeginUpdate(float);
    void ServiceDataStreamer(float);
    void HandleExplosion(const CExplosion &);
    void HandleBulletCollision(CBullet *, const CCollision &);
    IVolume *GetLocalBoundingVolume(ISceneNode::EVolumeType) const;
    IVolume *GetWorldBoundingVolume(ISceneNode::EVolumeType) const;
    int IsVisible(CDrawContext &) const;
    unsigned int IsDrawEnabled() const;
    EClsnId GetCollisionId() const;
    CWorldObject *AsWorldObject();
    const CWorldObject *AsWorldObject() const;
    unsigned char unknown_0[0x20];
    CWorldBound *bounds[4]; // +0x20; the sorted bound entries low x, high x, low y, high y.
    unsigned char unknown_30[0x38 - 0x30];
    // A dwi::CMemFactory in Frontline's reading, with free blocks chained through their first
    // word; only what Borrow and Return reach is declared, and the member names are descriptive.
    struct BlockPool {
        unsigned char unknown_0[4];
        void **freeList; // +4
        unsigned char unknown_8[4];
        int capacity;    // +0x0c
        int used;        // +0x10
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
    BlockPool blockPool; // +0x38
    unsigned char unknown_4c[4];
    unsigned char compartmentListHeader[0x60 - 0x50]; // +0x50, just before the list sentinel.
    CompartmentNode compartments; // +0x60
    unsigned char unknown_6c[4];
    int streaming; // +0x70
    unsigned char unknown_74[0xd0 - 0x74];
    unsigned char worldVolumeStorage[0x130 - 0xd0]; // +0xd0; a CWorldVolume, returned for every volume type.
    unsigned int drawEnabled; // +0x130
    unsigned char unknown_134[4];
    float progress;       // +0x138, numerator used by the foreground worker.
    int compartmentCount; // +0x13c, scaled by three. Name inferred.
    int sharedLoaded;    // +0x140
    char *archiveBuffer; // +0x144, optional separate RTC storage.
    void **borrowedBlocks[4]; // +0x148; what Borrow took, cleared by Return.
    unsigned char unknown_158[8]; // Gameloop_LoadLevel allocates 0x160 bytes.
};

#endif
