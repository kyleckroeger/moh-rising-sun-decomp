#ifndef MEMCLASS_H
#define MEMCLASS_H

/* The memory classes under EA's MEM_ functions. MEMBLOCK and MEMCLASS are named by the mangled symbols; their members are
   inferred from offsets and use. */
#include "EACore.h"

/* A block's header, right before its data */
struct MEMBLOCK {
    unsigned short magic;            /* 'BM' new, 'BF' free, 'BO' taken off the free list, 'BS' a class's own ones */
    unsigned short flags;            /* the class in the low six bits, and MB_... */
    int size;
    MEMBLOCK* next;                  /* neighbours in memory */
    MEMBLOCK* prev;
};

/* A free block has its list links where the data was (the split in two types is inferred from the size of the header). */
struct MEMFREEBLOCK : MEMBLOCK {
    MEMFREEBLOCK* freenext;
    MEMFREEBLOCK* freeprev;
};

static const int MB_FROMTOP = 0x100;
static const int MB_LARGEST = 0x200;
static const int MB_ALIGN2 = 0x400;     /* use the class's second alignment */
static const int MB_NAME = 0x1000;
static const int MB_SENTINEL = 0x2000;
static const int MB_FREE = 0x4000;
static const int MB_FIXED = 0x8000;

/* what a class's hooks are given */
struct MEMHOOKINFO {
    const char* name;
    int size;
    int align;
    int offset;
    int flags;
    void* address;
};

struct MEMCLASS {
    char name[8];
    MEMBLOCK* low;                   /* the class's first and last block */
    MEMBLOCK* high;
    MEMFREEBLOCK free;               /* head and tail of the free list, which is in address order */
    int granularity;                 /* sizes are rounded up to it */
    int alignment;                   /* with MB_ALIGN2 */
    int tailsize;                    /* added to each block's size */
    int flags;
    int locked;                      /* whether to use the mutex */
    MUTEX mutex;
    void* osblock;                   /* 0x58: the class's memory, from the OS heap, or 0 */
    void (*prealloc)(MEMHOOKINFO*);
    void (*postalloc)(MEMHOOKINFO*);
    void (*prefree)(MEMHOOKINFO*);
    void (*postfree)(MEMHOOKINFO*);
};

extern MEMCLASS* memclass[64];
extern int mb_default;                                                  /* the flags for 0 */
extern int (*MEM_allocfailcallback)(const char* name, int size, int flags); /* returns 1 to try again */

int MEM_tailsize(const char* name, int flags);
int MEM_initblock(MEMBLOCK* block, const char* name, int size, int tailsize, int flags, MEMBLOCK* prev, MEMBLOCK* next);
MEMBLOCK* FREE_find(MEMCLASS* cls, int size, int fromtop);
MEMBLOCK* FREE_findlargest(MEMCLASS* cls, int size, int fromtop);
int FREE_gettotalfree(MEMCLASS* cls, int fromtop);
void FREE_add(MEMCLASS* cls, MEMBLOCK* block);
void FREE_remove(MEMBLOCK* block);

/* The result's type is inferred from the implementation and Frontline's callers. */
extern "C" int MEMCLASS_create(int index, const char* name, void* address, int size, int granularity, int alignment,
                               int tailsize, bool sentinel, bool named, bool locked);
extern "C" int MEMCLASS_remove(int index);
extern "C" int MEMCLASS_getfree();

#endif
