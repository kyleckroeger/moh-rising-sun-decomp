// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#ifndef GAME_FACTORY_ALLOCATION_H
#define GAME_FACTORY_ALLOCATION_H
#include "PlacementNew.h"
#include <string.h>

extern const int BUFSTART_PADSIZE;
extern const int BUFEND_PADSIZE;
void DebugMsg(const char *, ...);
// The factory header in front of each pooled object.
class CGameObjectFactory;
struct GameObjectEntry {
    CGameObjectFactory *factory;
    void *object; // +0x04 is the object's game-object view.
    unsigned int id; // +0x08 is zero while free.
    bool IsUsed() const { return id != 0; }
};
class CGameObjectFactory {
  public:
    int maxObjects;  // +0x00
    int numObjects;  // +0x04
    float recycleThreshold;
    int objectSize;  // +0x0c
    char *objects;   // +0x10
    unsigned int nextId; // +0x14
    unsigned char unknown_18[0x20 - 0x18];
    CGameObjectFactory();
    int Init(int, int, float);
    void Reset();
    void Shutdown();
    void CheckRecycleThreshold();
    template <class T> void *AllocateGameObject(T *&object);
};
// The game-object view starts with a pointer back to its factory entry.
template <class T> static inline void *GameObjectView(T *object) {
    return object ? (char *)object + T::EntryOffset : 0;
}
template <class T> inline void *CGameObjectFactory::AllocateGameObject(T *&object) {
    object = 0;
    CheckRecycleThreshold();
    int stride = objectSize + BUFSTART_PADSIZE + BUFEND_PADSIZE;
    if (numObjects == maxObjects) {
        DebugMsg("Warning: CGameObjectFactory::AllocateGameObject: max number of objects (%d) are already allocated.\n", maxObjects);
        return 0;
    }
    for (int i = 0; i < maxObjects; i++) {
        GameObjectEntry *entry = (GameObjectEntry *)(objects + i * stride);
        if (!entry->IsUsed()) {
            numObjects++;
            nextId++;
            char *storage = (char *)entry + BUFSTART_PADSIZE;
            entry->id = nextId;
            entry->object = 0;
            memset(storage, 0, objectSize);
            object = new (storage) T;
            void *view = GameObjectView(object);
            entry->id = nextId;
            entry->object = view;
            *(GameObjectEntry **)((char *)object + T::EntryOffset) = entry;
            return GameObjectView(object);
        }
    }
    return 0;
}

#endif
