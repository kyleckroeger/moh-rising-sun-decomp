// AI-assisted GR8E69 interface. See docs/research/base-destructors.md.
#ifndef GAME_IGAMEOBJECT_H
#define GAME_IGAMEOBJECT_H
#pragma interface
struct GameObjectRecord;
class IGameObject {
  public:
    GameObjectRecord *record; // GameObjectFactory.h
    virtual ~IGameObject() {}
    virtual void IGO_Recycle();
    void IGO_Destroy(); // Returns the object to its pool.
};
#endif
