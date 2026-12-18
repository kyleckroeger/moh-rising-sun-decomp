// Stream and registration names from GR8E69. Field names are inferred.
#ifndef MOH_SERIALIZE_INPUT_H
#define MOH_SERIALIZE_INPUT_H
#pragma interface
#include "CharacterOperation.h"

class Serialize_MemManager {
  public:
    void reset();
};

namespace Serialize {
class In : public Any {
    typedef _STL::map<const void *, unsigned int, _STL::greater<const void *> > Ranges;
    char *base;
    unsigned int size;
    Ranges *ranges; // +12, accessed by serialized and start but not set by the constructor.

  public:
    In(char *, unsigned int);
    int serialized(const void *) const;
    virtual void serialize(void *, unsigned int, unsigned int);
    virtual int serialize_ptr(void *, void *);
    virtual void start(void *, unsigned int, unsigned int);
    virtual void finish(void *);
    virtual int in() const;
    virtual int out() const;
};
} // namespace Serialize

class IRegisterSerializable {
  public:
    virtual void Restore(Serializable *) = 0;
    static void Register(const char *, IRegisterSerializable *);
    static void DoRestore(int, Serializable *);
};

#endif
