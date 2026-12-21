// AI-assisted GR8E69 interface. See docs/research/base-destructors.md.
#ifndef GAME_CUIOBJECT_H
#define GAME_CUIOBJECT_H
#pragma interface
class FEObject;
class FEPackage;
class CUIObject {
  public:
    virtual ~CUIObject() {} // table at +0
    virtual void Update(float) = 0;
    virtual void Draw() = 0;
    virtual void ProcessUIEvent(unsigned int, unsigned int, FEObject *, FEPackage *) = 0;
    virtual void ProcessSoundEvent(unsigned int, unsigned int, FEObject *, FEPackage *) = 0;
};
#endif
