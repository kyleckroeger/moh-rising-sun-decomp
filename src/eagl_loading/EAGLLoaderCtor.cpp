// AI-assisted GR8E69 reconstruction. See docs/research/loader-resolution.md.
#if defined(DECOMP_COMPARE)
#include "profile.h"
#include <new>
#include "EAGLLoader.h"
#include "EAGLDynamicLoader.h"
#include <string.h>

using namespace EAGL;

extern "C" char *SHAPE_name(void *, int, char *);
extern const char *SHAPE_SYMBOLPREFIX;
static const char tarPrefix[] __attribute__((section(".rodata.prefix"), aligned(4))) = "moh_tar";

// Keep wrapping additions and the two arithmetic shifts in the lookup callback.
static inline unsigned hashPart(unsigned hash, const char *p) {
    while (*p) {
        hash += (signed char)*p++;
        hash += hash << 10;
        hash ^= (int)hash >> 6;
    }
    return hash;
}

static inline int finishHash(unsigned hash) {
    hash += hash << 3;
    hash ^= (int)hash >> 11;
    hash += hash << 15;
    return hash;
}

struct EAGLInitMap {
    struct Entry {
        int hash;
        const void *data;
        Entry *next;
    };
    int count;
    Entry entries[4096];
    Entry *buckets[4096];

    EAGLInitMap() : count(0) {
        memset(entries, 0, sizeof(entries));
        memset(buckets, 0, sizeof(buckets));
    }

    void insert(int hash, const void *const &data) {
        // Signed remainders can put the slot in the tail of the entry storage.
        // Compute its byte position relative to this entire map.
        int index = hash % 4096;
        int next = count++;
        Entry *entry = &entries[next];
        entry->hash = hash;
        entry->data = data;
        char *start = (char *)this + sizeof(count) + sizeof(entries);
        Entry **slot = (Entry **)(start + index * (int)sizeof(Entry *));
        entry->next = *slot;
        *slot = entry;
    }
};

extern EAGLInitMap *g_pEAGLInitMap __asm__("_45_GLOBAL_.N.source_system_EAGLLoader.cppkRaaaa.g_pEAGLInitMap");
extern Constructor oldTARConstructor __asm__("_45_GLOBAL_.N.source_system_EAGLLoader.cppkRaaaa.oldTARConstructor");
extern void *EAGLResolveSymbol(const char *, bool &)
    __asm__("EAGLResolveSymbol__45_GLOBAL_.N.source_system_EAGLLoader.cppkRaaaaPCcRb");
extern void TARConstructor(void *, DynamicLoader *, const char *)
    __asm__("TARConstructor__45_GLOBAL_.N.source_system_EAGLLoader.cppkRaaaaPvPQ24EAGL13DynamicLoaderPCc");

namespace EALA {
EAGLLoader::EAGLLoader(void *data, unsigned int size, bool owns, void *relocations, const char *shapes)
    : ownsData(owns) {
    dynamicLoader = new DynamicLoader(data, size, relocations, true, EAGLResolveSymbol);
    if (dynamicLoader) {
        char name[16];
        strcpy(name, SHAPE_SYMBOLPREFIX);
        EAGLInitMap initMap;
        g_pEAGLInitMap = &initMap;

        DynamicLoader::Symbol symbol;
        int index = 0;
        while (dynamicLoader->GetNextSymbol("EAGL::TAR", index, symbol)) {
            if (symbol.data && !strncmp(symbol.name, tarPrefix, 7)) {
                unsigned prefix = hashPart(0, "RUNTIME_ALLOC::");
                unsigned hash = hashPart(prefix, symbol.name);
                g_pEAGLInitMap->insert(finishHash(hash), symbol.data);
            }
        }
        if (shapes) {
            const int *directory = (const int *)shapes;
            int count = directory[2];
            for (int i = 0; i < count; ++i) {
                SHAPE_name((void *)shapes, i, name + 6);
                name[10] = 0;
                const char *shape = shapes + directory[5 + 2 * i];
                g_pEAGLInitMap->insert(finishHash(hashPart(0, name)), shape);
            }
        }

        oldTARConstructor = DynamicLoader::gConsPool.FindConstructor("EAGL::TAR");
        Destructor destroy = DynamicLoader::gConsPool.FindDestructor("EAGL::TAR");
        DynamicLoader::gConsPool.RemoveType("EAGL::TAR");
        DynamicLoader::gConsPool.AddType("EAGL::TAR", TARConstructor, destroy);
        dynamicLoader->Resolve();
        DynamicLoader::gConsPool.RemoveType("EAGL::TAR");
        DynamicLoader::gConsPool.AddType("EAGL::TAR", oldTARConstructor, destroy);
        g_pEAGLInitMap = 0;
    } else if (ownsData) {
        ::operator delete(data);
    }
}
} // namespace EALA
#endif
