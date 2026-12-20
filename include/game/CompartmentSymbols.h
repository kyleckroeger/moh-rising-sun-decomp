// GR8E69 compartment symbol table. The signed shifts and remainder follow
// the PowerPC lookup, including offsets before the first bucket.
#ifndef GAME_COMPARTMENT_SYMBOLS_H
#define GAME_COMPARTMENT_SYMBOLS_H
#include "EAGLModel.h"
#include <stdio.h>
#include <string.h>

class CompartmentSymbols {
  public:
    typedef EAGL::Model::Variable Variable;
    struct Entry {
        int hash;
        Variable *variable;
        Entry *next;
        Entry() : variable(0) {}
    };
    int count;
    Entry entries[4096];
    Entry *buckets[4096];

    CompartmentSymbols() : count(0) {
        memset(entries, 0, sizeof(entries));
        memset(buckets, 0, sizeof(buckets));
    }
    static int Accumulate(int h, const char *text) {
        while (*text) {
            h = (unsigned int)h + *text++;
            h += (unsigned int)h << 10;
            h ^= h >> 6;
        }
        return h;
    }
    static int Hash(const char *digits, const char *name) {
        int h = Accumulate(0, digits);
        h = Accumulate(h, name);
        h += (unsigned int)h << 3;
        h ^= h >> 11;
        return h + ((unsigned int)h << 15);
    }
    Entry *&Bucket(int key) {
        // A negative remainder addresses the tail of the entry storage.
        int index = key % 4096;
        char *base = (char *)this + sizeof(count) + sizeof(entries);
        return *(Entry **)(base + index * (int)sizeof(Entry *));
    }
    void Insert(int key, Variable *v) {
        Entry *&slot = Bucket(key);
        Entry *entry = &entries[count++];
        entry->hash = key;
        entry->variable = v;
        entry->next = slot;
        slot = entry;
    }
    struct Iterator {
        int hash;
        Entry *entry;
        Iterator(int hash = 0, Entry *entry = 0) : hash(hash), entry(entry) {}
        void operator++() {
            while (entry) {
                entry = entry->next;
                if (!entry || entry->hash == hash)
                    break;
            }
        }
        bool operator!=(const Iterator &other) const { return entry != other.entry; }
    };
    Iterator Find(int key) {
        Entry *entry = Bucket(key);
        while (entry && entry->hash != key)
            entry = entry->next;
        return entry ? Iterator(key, entry) : Iterator();
    }
};
#endif
