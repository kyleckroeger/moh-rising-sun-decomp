// EA's memory allocation (memalloc.cpp). A free block of the class is aligned from the bottom, or from the top with
// MB_FROMTOP, and a large enough remainder goes back on the free list. The failure callback can ask for another try.
// Adapted from the Frontline decompilation (CC0), see docs/research/frontline-runtime.md. Rising Sun also calls the class's
// hooks, and passes them no name even when the caller supplies one.
#include "MemClass.h"

int MEM_tailsize(const char* name, int flags) {
    return memclass[flags & 0x3f]->tailsize;
}

static inline MEMHOOKINFO* AllocationInfo(MEMHOOKINFO* info, const char* name, int size, int align, int offset, int flags, void* address) {
    info->name = name;
    info->size = size;
    info->align = align;
    info->offset = offset;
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
    MEMBLOCK saved; // the links, before the new header overwrites them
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
            MUTEX_lock(&cls->mutex);
        classalign = cls->granularity - 1;
        if (align == 0)
            alignmask = (flags & MB_ALIGN2 ? cls->alignment : cls->granularity) - 1;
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
            MEM_initblock((MEMBLOCK*)(result - 16), name, size, cls->tailsize, flags, header->prev, header->next);
        } else if (MEM_allocfailcallback) {
            retry = MEM_allocfailcallback(name, size, flags);
        }
        if (cls->locked)
            MUTEX_unlock(&cls->mutex);
    } while (retry == 1);
    if (cls->postalloc) {
        if (!pinfo)
            pinfo = AllocationInfo(&info, name, size, align, offset, flags, result);
        info.address = result;
        cls->postalloc(pinfo);
    }
    return result;
}

void* MEM_allocalign(const char* name, int size, int align, int offset, int flags) {
    return MEM_allocaligna(name, size, align, offset, flags, true);
}

void* MEM_alloc(const char* name, int size, int flags) {
    return MEM_allocaligna(name, size, 0, 0, flags, true);
}

void* MEM_allocz(const char* name, int size, int flags) {
    return MEM_allocaligna(name, size, 0, 0, flags, false);
}
