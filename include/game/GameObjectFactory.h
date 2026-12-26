// AI-assisted reconstruction from GR8E69; see docs/SceneObjects.md. CGameObjectFactory: a pool of equally sized game
// objects. Class, method and template names come from the symbols; the record, its members and the factory's are inferred.
#ifndef GAME_GAME_OBJECT_FACTORY_H
#define GAME_GAME_OBJECT_FACTORY_H
#include "IGameObject.h"
#include "PlacementNew.h"
#include <string.h>

// Bytes around each object in the pool; defined outside GameObjectFactory.cpp.
extern const int BUFSTART_PADSIZE;
extern const int BUFEND_PADSIZE;
void DebugMsg(const char *, ...);
class CGameObjectFactory;
// The sixteen bytes before each pool object. Serial 0 marks a free record.
struct GameObjectRecord {
    CGameObjectFactory *factory;
    IGameObject *object;
    unsigned int serial;
    int unused;
    bool InUse() const { return serial != 0; }
};
class CGameObjectFactory {
  public:
    CGameObjectFactory();
    int Init(int, int, float);
    void Reset();
    void Shutdown();
    void FreeGameObject(IGameObject *);
    void InitializePool();
    void FreeAllObjects();
    void CheckRecycleThreshold();
    template <class T> IGameObject *AllocateGameObject(T *&object);

    int objectCount;        // +0x00
    int activeCount;        // +0x04
    float recycleThreshold; // +0x08; a fraction of the pool.
    int objectSize;         // +0x0c
    char *pool;             // +0x10
    unsigned int serial;    // +0x14
    unsigned char unknown_18[0x20 - 0x18];
} __attribute__((aligned(16))); // Every factory holds its pools at a multiple of 16, and so mainloop.cpp's start there.
template <class T> inline IGameObject *CGameObjectFactory::AllocateGameObject(T *&object) {
    object = 0;
    CheckRecycleThreshold();
    int stride = objectSize + BUFSTART_PADSIZE + BUFEND_PADSIZE;
    if (activeCount == objectCount) {
        DebugMsg("Warning: CGameObjectFactory::AllocateGameObject: max number of objects (%d) are already allocated.\n", objectCount);
        return 0;
    }
    for (int i = 0; i < objectCount; i++) {
        GameObjectRecord *entry = (GameObjectRecord *)(pool + i * stride);
        if (!entry->InUse()) {
            activeCount++;
            serial++;
            void *storage = (char *)entry + BUFSTART_PADSIZE;
            entry->serial = serial;
            entry->object = 0;
            memset(storage, 0, objectSize);
            object = new (storage) T;
            IGameObject *base = object;
            entry->serial = serial;
            entry->object = base;
            object->record = entry;
            return (IGameObject *)object;
        }
    }
    return 0;
}

#endif
