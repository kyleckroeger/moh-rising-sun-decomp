// AI-assisted reconstruction from GR8E69 of source/system/freepool.h, which the label of its allocation names: objects of
// one type in one block, each followed by the link that puts it on an active or a free list. The names of the class and its
// members are inferred; the order of the storage is the code's.
#ifndef GAME_FREE_POOL_H
#define GAME_FREE_POOL_H
extern "C" void *DWI_alloc(const char *, int, int);
extern "C" int DWI_free(void *);

template <class T> class FreePool {
  public:
    struct Node {
        unsigned char object[sizeof(T)] __attribute__((aligned(16)));
        Node *next;
        T *Object() { return (T *)object; }
    };
    FreePool() : storage(0), active(0), free(0), capacity(0), count(0) {}
    void Init(int size) {
        capacity = size;
        storage = (Node *)DWI_alloc("source/system/freepool.h:38", size * sizeof(Node), 1024);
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
    Node *First() { return active; }
    // An unused object, without a check that there is one.
    T *Pop() {
        Node *item = free;
        free = item->next;
        item->next = active;
        active = item;
        count++;
        return item->Object();
    }
    T *Alloc() {
        Node *item = free;
        if (!item)
            return 0;
        free = item->next;
        item->next = active;
        active = item;
        count++;
        return item->Object();
    }
    // Unlinks without checking that the item is active.
    void Free(T *object) {
        Node *item = (Node *)object;
        if (item == active) {
            active = item->next;
        } else {
            for (Node *p = active; p; p = p->next) {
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

    Node *storage;
    Node *active;
    Node *free;
    int capacity;
    int count;
};
#endif
