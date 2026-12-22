// Scoped base-class view; see docs/research/card-interface-lifecycle.md.
#ifndef GAME_REALMC_BASE_INTERFACE_H
#define GAME_REALMC_BASE_INTERFACE_H
#pragma interface
namespace Realmc {
class BaseInterface {
public:
    virtual int AddRef() = 0;
    virtual int Release() = 0;
    virtual void Unknown18() = 0;
    virtual void Unknown20() = 0;
    virtual void Unknown28() = 0;
    virtual void Unknown30() = 0;
    virtual void Unknown38() = 0;
    virtual void Unknown40() = 0;
    virtual void Unknown48() = 0;
    virtual void Unknown50() = 0;
    virtual void Unknown58() = 0;
    virtual void Unknown60() = 0;
    virtual void Unknown68() = 0;
    virtual void Unknown70() = 0;
    virtual void Unknown78() = 0;
    virtual void Unknown80() = 0;
    virtual void Unknown88() = 0;
    virtual void Unknown90() = 0;
    virtual void Unknown98() = 0;
    virtual void UnknownA0() = 0;
    virtual void UnknownA8() = 0;
    virtual void UnknownB0() = 0;
    virtual void UnknownB8() = 0;
    virtual void UnknownC0() = 0;
    virtual void UnknownC8() = 0;
    virtual void UnknownD0() = 0;
    virtual void UnknownD8() = 0;
    virtual ~BaseInterface() {}
};
}
#endif
