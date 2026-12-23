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
    static int Accumulate(const char *text, int h) {
        while (*text) {
            h = (unsigned int)h + *text++;
            h += (unsigned int)h << 10;
            h ^= h >> 6;
        }
        return h;
    }
    // The name's hash includes the final mixing; the digits' does not.
    static int Finish(const char *text, int h) {
        while (*text) {
            h = (unsigned int)h + *text++;
            h += (unsigned int)h << 10;
            h ^= h >> 6;
        }
        h += (unsigned int)h << 3;
        h ^= h >> 11;
        return h + ((unsigned int)h << 15);
    }
    static int Hash(const char *digits, const char *name) {
        int h = Accumulate(digits, 0);
        return Finish(name, h);
    }
    Entry *&Bucket(int key) {
        // A negative remainder addresses the tail of the entry storage.
        int offset = key % 4096 * (int)sizeof(Entry *);
        char *base = (char *)this + sizeof(count) + sizeof(entries);
        return *(Entry **)(base + offset);
    }
    void Insert(int key, Variable *const &v) {
        Entry *&slot = Bucket(key);
        int n = count++;
        Entry *entry = &entries[n];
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
        for (Entry *entry = Bucket(key); entry; entry = entry->next) {
            if (entry->hash == key)
                return Iterator(key, entry);
        }
        return Iterator();
    }
};
#endif
