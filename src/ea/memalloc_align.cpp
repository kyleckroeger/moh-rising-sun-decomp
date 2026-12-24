// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-runtime.md.
// The flag bits and free-list algorithm agree. Rising Sun also invokes the
// class allocation hooks, and passes a null name even when the caller supplies one.
struct MEMBLOCK {
    unsigned short magic;
    unsigned short flags;
    int size;
    MEMBLOCK* next;
    MEMBLOCK* prev;
};

/* inferred: what the allocation hooks are given */
struct MEMHOOKINFO {
    const char* name;
    int size;
    int field08;
    int field0c;
    int flags;
    void* address;
};

struct MEMCLASS {
    char name[8];
    MEMBLOCK* low;
    MEMBLOCK* high;
    MEMBLOCK free;
    MEMBLOCK* field20;
    MEMBLOCK* field24;
    int field28;
    int alignment;
    int field30;
    int flags;
    int locked;
    int mutex[8];
    void (*prealloc)(MEMHOOKINFO*);
    void (*postalloc)(MEMHOOKINFO*);
    void (*prefree)(MEMHOOKINFO*);
    void (*postfree)(MEMHOOKINFO*);
};

static const int MB_FROMTOP = 0x100;
static const int MB_LARGEST = 0x200;
static const int MB_ALIGN2 = 0x400;

extern MEMCLASS* memclass[64];
extern int mb_default;
extern int (*MEM_allocfailcallback)(const char*, int, int);

extern "C" {
void MUTEX_lock(void*);
void MUTEX_unlock(void*);
}
int MEM_tailsize(const char*, int);
int MEM_initblock(MEMBLOCK*, const char*, int, int, int, MEMBLOCK*, MEMBLOCK*);
MEMBLOCK* FREE_find(MEMCLASS*, int, int);
MEMBLOCK* FREE_findlargest(MEMCLASS*, int, int);
void FREE_remove(MEMBLOCK*);
void FREE_add(MEMCLASS*, MEMBLOCK*);

static inline MEMHOOKINFO* AllocationInfo(MEMHOOKINFO* info, const char* name, int size, int align, int offset, int flags, void* address) {
    info->name = name;
    info->size = size;
    info->field08 = align;
    info->field0c = offset;
    info->flags = flags;
    info->address = address;
    return info;
}

static void* MEM_allocaligna(const char* name, int size, int align, int offset, int flags, bool) {
    MEMBLOCK* block;
    int needed;
    char* result = 0;
    int total;
    int classalign;
    int alignmask;
    MEMBLOCK* header;
    int retry;
    MEMCLASS* cls;
    int blocksize;
    MEMBLOCK* rest;
    MEMHOOKINFO info;
    MEMBLOCK saved;
    MEMHOOKINFO* pinfo;

    name = 0;
    if (!flags)
        flags = mb_default;
    cls = memclass[flags & 0x3f];
    if (!cls)
        return 0;
    pinfo = 0;
    if (cls->prealloc) {
        pinfo = AllocationInfo(&info, name, size, align, offset, flags, result);
        cls->prealloc(pinfo);
    }
    if (size < 0)
        return 0;
    do {
        retry = 0;
        if (cls->locked)
            MUTEX_lock(cls->mutex);
        classalign = cls->field28 - 1;
        if (align == 0)
            alignmask = (flags & MB_ALIGN2 ? cls->alignment : cls->field28) - 1;
        else
            alignmask = align - 1;
        needed = size + MEM_tailsize(name, flags);
        needed = needed < 8 ? 8 : needed;
        total = needed + 16 + alignmask;
        if (flags & MB_LARGEST)
            block = FREE_findlargest(cls, total, flags & MB_FROMTOP);
        else
            block = FREE_find(cls, total, flags & MB_FROMTOP);
        if (block) {
            blocksize = block->size;
            rest = 0;
            FREE_remove(block);
            saved.next = block->next;
            saved.prev = block->prev;
            if (flags & MB_FROMTOP) {
                result = (char*)(((unsigned int)block + blocksize - needed + offset) & ~alignmask) - offset;
                rest = block;
            } else {
                result = (char*)(((unsigned int)block + 16 + alignmask + offset) & ~alignmask) - offset;
            }
            header = (MEMBLOCK*)(result - 16);
            header->next = saved.next;
            header->prev = saved.prev;
            if (blocksize - total > classalign + 48) {
                if (flags & MB_FROMTOP) {
                    rest->next->prev = header;
                    header->next = rest->next;
                    header->prev = rest;
                    MEM_initblock(rest, 0, 0, 0, 0, rest->prev, header);
                    FREE_add(cls, rest);
                } else {
                    rest = (MEMBLOCK*)((unsigned int)(result + needed + classalign) & ~classalign);
                    header->next->prev = rest;
                    header->prev->next = header;
                    MEM_initblock(rest, 0, 0, 0, 0, header, header->next);
                    FREE_add(cls, rest);
                    header->next = rest;
                }
            } else {
                header->next->prev = header;
                header->prev->next = header;
            }
            MEM_initblock((MEMBLOCK*)(result - 16), name, size, cls->field30, flags, header->prev, header->next);
        } else if (MEM_allocfailcallback) {
            retry = MEM_allocfailcallback(name, size, flags);
        }
        if (cls->locked)
            MUTEX_unlock(cls->mutex);
    } while (retry == 1);
    if (cls->postalloc) {
        if (!pinfo)
            pinfo = AllocationInfo(&info, name, size, align, offset, flags, result);
        info.address = result;
        cls->postalloc(pinfo);
    }
    return result;
}
