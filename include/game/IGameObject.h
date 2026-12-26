// AI-assisted GR8E69 interface. See docs/research/base-destructors.md.
#ifndef GAME_IGAMEOBJECT_H
#define GAME_IGAMEOBJECT_H
#pragma interface
class IGameObject {
  public:
    unsigned char unknown_0[4];
    virtual ~IGameObject() {}
    virtual void IGO_Recycle();
    void IGO_Destroy(); // Returns the object to its pool.
};
#endif
