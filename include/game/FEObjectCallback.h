// AI-assisted GR8E69 interface. See docs/research/base-destructors.md.
#ifndef GAME_FEOBJECTCALLBACK_H
#define GAME_FEOBJECTCALLBACK_H
#pragma interface
class FEObject;
class FEObjectCallback {
  public:
    FEObjectCallback() {}
    virtual ~FEObjectCallback() {}
    virtual int Callback(FEObject *) = 0;
};
#endif
