// AI-assisted reconstruction from GR8E69 of source/system/freepool.h, which the label of its allocation names: objects of
// one type in one block, linked through their own next member into an active and a free list. The class's name and those of
// its members are inferred; the order of the storage is the code's.
#ifndef GAME_FREE_POOL_H
#define GAME_FREE_POOL_H
extern "C" void *DWI_alloc(const char *, int, int);
extern "C" int DWI_free(void *);

template <class T> class FreePool {
  public:
    FreePool() : storage(0), active(0), free(0), capacity(0), count(0) {}
    void Init(int size) {
        capacity = size;
        storage = (T *)DWI_alloc("source/system/freepool.h:38", size * sizeof(T), 1024);
        Reset();
    }
    void Reset() {
        active = 0;
        free = storage;
        count = 0;
        if (capacity > 0) {
            free[capacity - 1].next = 0;
            for (int i = 0; i < capacity - 1; i++)
                free[i].next = &free[i + 1];
        }
    }
    void Shutdown() {
        DWI_free(storage);
        capacity = 0;
        count = 0;
        storage = 0;
        active = 0;
        free = 0;
    }
    T *First() { return active; }
    T *Alloc() {
        T *item = free;
        if (!item)
            return 0;
        free = item->next;
        item->next = active;
        active = item;
        count++;
        return item;
    }
    // Unlinks without checking that the item is active.
    void Free(T *item) {
        if (item == active) {
            active = item->next;
        } else {
            for (T *p = active; p; p = p->next) {
                if (p->next == item) {
                    p->next = item->next;
                    break;
                }
            }
        }
        count--;
        item->next = free;
        free = item;
    }

    T *storage;
    T *active;
    T *free;
    int capacity;
    int count;
};
#endif
