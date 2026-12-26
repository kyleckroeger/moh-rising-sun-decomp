// AI-assisted reconstruction of source/system/serialize.cpp; see docs/Animation.md.
#pragma implementation "SerializeInput.h"
#include "profile.h"
#include "SerializeInput.h"

class Serialize_MemManager {
  public:
    Serialize_MemManager() { reset(); }
    void *alloc(unsigned int);
    void reset();
};

// Stand-in. Proven: this function's name and place, because the compiler names a file's startup function after the
// file's first global function. The linker removed it, so its return type and body are guesses.
void *Serialize_MemManager::alloc(unsigned int) { return 0; }

void Serialize_MemManager::reset() {}

Serialize_MemManager g_serializeMem;

void Serializable::operator delete(void *) {}

namespace Serialize {
In::In(char *data, unsigned int length) : base(data), size(length) {}

int In::serialized(const void *data) const {
    Ranges::const_iterator it = ranges->lower_bound(data);
    Ranges::const_iterator end = ranges->end();
    if (it != end) {
        if ((const char *)it->first + it->second <= data)
            it = end;
    }
    return it != end;
}

void In::serialize(void *, unsigned int, unsigned int) {}

int In::serialize_ptr(void *slot, void *offset) {
    if (offset) {
        void *data = base + (unsigned int)offset;
        *(void **)slot = data;
        if (!serialized(data))
            return 1;
    }
    return 0;
}

void In::start(void *data, unsigned int length, unsigned int) {
    (*ranges)[data] = length;
}

void In::finish(void *) {}
} // namespace Serialize

unsigned int size_of(Serializable &object) {
    return RoundUp(object.SizeOf(), 4);
}

static int HashClassName(const char *name) {
    int hash = 0;
    while (*name) {
        hash += (signed char)*name++;
        hash += hash << 10;
        hash ^= hash >> 6;
    }
    hash += hash << 3;
    hash ^= hash >> 11;
    return hash + (hash << 15);
}

Serialize::Any &operator<<(Serialize::Any &stream, Serializable *&object) {
    if (stream.serialize_ptr(&object, object)) {
        int *slot = (int *)object;
        int saved = *slot;
        int key = saved;
        if (stream.out())
            key = HashClassName(object->ClassName());
        else {
            IRegisterSerializable::DoRestore(key, object);
            saved = *slot;
        }
        stream.start(object, size_of(*object), 4);
        if (stream.out()) {
            *slot = key;
            stream << *slot;
            *slot = saved;
        }
        object->Serialize(stream);
        stream.finish(object);
    }
    return stream;
}

typedef _STL::map<int, IRegisterSerializable *> Registry;

static Registry &getRegistryMap() {
    static Registry registryMap;
    return registryMap;
}

void IRegisterSerializable::Register(const char *name, IRegisterSerializable *handler) {
    int key = HashClassName(name);
    getRegistryMap()[key] = handler;
}

void IRegisterSerializable::DoRestore(int key, Serializable *object) {
    getRegistryMap()[key]->Restore(object);
}

