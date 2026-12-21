// Scoped map binding view. These constructors and destructors are out-of-line here.
// The full control bodies are in FnStatelessQ.h and FnStatelessF3.h.
#ifndef GAME_STATELESS_MAP_BINDING_H
#define GAME_STATELESS_MAP_BINDING_H
#pragma interface
#include "StatelessQ.h"
#include "StatelessF3.h"
namespace EAGLAnim {
class FnStatelessQ : public FnAnimMemoryMap {
  public:
    FnStatelessQ();
    virtual ~FnStatelessQ();

  protected:
    unsigned short mPrevKey;
    unsigned char mUseFPS, mFPS;
    const BoneMask *mBoneMask;
};
class FnStatelessF3 : public FnAnimMemoryMap {
  public:
    FnStatelessF3();
    virtual ~FnStatelessF3();
    virtual void SetAnimMemoryMap(AnimMemoryMap *);

  protected:
    unsigned short mPrevKey;
    unsigned char mUseFPS, mFPS;
    const BoneMask *mBoneMask;
};
} // namespace EAGLAnim
#endif
