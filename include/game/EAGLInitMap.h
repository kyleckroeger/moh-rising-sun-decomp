#ifndef GAME_EAGL_INIT_MAP_H
#define GAME_EAGL_INIT_MAP_H
// AI-assisted GR8E69 reconstruction. See docs/research/loader-resolution.md.
#include <string.h>

// Keep wrapping additions and the two arithmetic shifts in the lookup callback.
static inline unsigned hashPart(unsigned hash, const char *p) {
    while (*p) {
        hash += (signed char)*p++;
        hash += hash << 10;
        hash ^= (int)hash >> 6;
    }
    return hash;
}

static inline int hashKey(const char *p, unsigned hash = 0) {
    while (*p) {
        hash += (signed char)*p++;
        hash += hash << 10;
        hash ^= (int)hash >> 6;
    }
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
    struct iterator {
        int hash;
        Entry *entry;
        iterator() : hash(0), entry(0) {}
        iterator(int h, Entry *e) : hash(h), entry(e) {}
        bool operator!=(const iterator &other) const { return entry != other.entry; }
        iterator &operator++() {
            while (entry) {
                entry = entry->next;
                if (!entry || entry->hash == hash)
                    break;
            }
            return *this;
        }
    };
    int count;
    Entry entries[4096];
    Entry *buckets[4096];

    EAGLInitMap() : count(0) {
        memset(entries, 0, sizeof(entries));
        memset(buckets, 0, sizeof(buckets));
    }

    iterator end() { return iterator(); }
    // A negative remainder refers to storage within the tail of the entry array.
    iterator find(int hash) {
        int index = hash % 4096;
        char *start = (char *)this + sizeof(count) + sizeof(entries);
        for (Entry *entry = *(Entry **)(start + index * (int)sizeof(Entry *)); entry; entry = entry->next) {
            if (entry->hash == hash)
                return iterator(hash, entry);
        }
        return end();
    }

    void insert(int hash, const void *const &data) {
        // Signed remainders can put the slot in the tail of the entry storage.
        // Compute its byte position relative to this entire map.
        int index = hash % 4096;
        int offset = index * (int)sizeof(Entry *);
        char *start = (char *)this + sizeof(count) + sizeof(entries);
        Entry **slot = (Entry **)(start + offset);
        int next = count++;
        Entry *entry = &entries[next];
        entry->hash = hash;
        entry->data = data;
        entry->next = *slot;
        *slot = entry;
    }
};

extern EAGLInitMap *g_pEAGLInitMap __asm__("_45_GLOBAL_.N.source_system_EAGLLoader.cppkRaaaa.g_pEAGLInitMap");
#endif
