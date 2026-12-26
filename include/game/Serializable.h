// The base of the objects that a Serialize stream reads in place, and the stream's operators for plain values and
// object pointers. The class and its functions are named in the symbols. See docs/Animation.md and docs/Loading.md.
#ifndef GAME_SERIALIZABLE_H
#define GAME_SERIALIZABLE_H
#include "SerializeAny.h"

// The small members are defined in the classes, as in the original. Units that are still fragments only see them
// declared, because the unit that owns the bodies is separate.
#ifdef GAME_WHOLE_FILE
#define IN_CLASS(body) body
#else
#define IN_CLASS(body) ;
#endif

// Serialized objects restore their tables through a NoInit constructor, so they have no constructing base.
class Serializable {
  public:
    // Restore passes a zero-initialized word by reference. Only that storage
    // and the name NoInit are known, not the tag's historical declaration.
    struct NoInit { unsigned int value; };
    virtual void Serialize(Serialize::Any &stream) = 0;
    virtual unsigned int SizeOf() const = 0;
    virtual const char *ClassName() const = 0;
    void operator delete(void *p);
};

Serialize::Any &operator<<(Serialize::Any &stream, Serializable *&object);
template <class T> inline Serialize::Any &operator<<(Serialize::Any &stream, T &value) {
    stream.serialize(&value, sizeof(T), 1);
    return stream;
}
inline unsigned int RoundUp(const unsigned int &value, const unsigned int &alignment) {
    unsigned int rounded = value - 1;
    rounded += alignment;
    return rounded / alignment * alignment;
}
#endif
