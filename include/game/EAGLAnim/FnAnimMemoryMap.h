// An animation function over memory-mapped data. See docs/Animation.md.
#ifndef MOH_EAGLANIM_FNANIMMEMORYMAP_H
#define MOH_EAGLANIM_FNANIMMEMORYMAP_H
#include "AnimCore.h"

namespace EAGLAnim {
// Original symbols: __Q28EAGLAnim15FnAnimMemoryMap (ctor, 0x801ee1c0),
// _._Q28EAGLAnim15FnAnimMemoryMap (dtor, 0x801ee1e0).
// mpAnim at offset 12 (reference name).
class FnAnimMemoryMap : public FnAnim {
  public:
    FnAnimMemoryMap();
    virtual ~FnAnimMemoryMap();
    virtual void SetAnimMemoryMap(AnimMemoryMap *anim);
    virtual AnimMemoryMap *GetAnimMemoryMap();
    virtual const AnimMemoryMap *GetAnimMemoryMap() const;
    // Override observed in the FnDeltaF1 vtable (slot +16 = 0x801ee22c).
    virtual unsigned short GetTargetCheckSum() const;

  protected:
    AnimMemoryMap *mpAnim;
};

} // namespace EAGLAnim

#endif
