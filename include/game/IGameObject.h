// AI-assisted GR8E69 interface. See docs/research/base-destructors.md.
#ifndef GAME_IGAMEOBJECT_H
#define GAME_IGAMEOBJECT_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
struct GameObjectRecord;
class IGameObject {
  public:
    GameObjectRecord *record; // GameObjectFactory.h
    virtual ~IGameObject() {}
#ifdef GAME_WHOLE_FILE
    virtual void IGO_Recycle() {}
#else
    virtual void IGO_Recycle();
#endif
    void IGO_Destroy(); // Returns the object to its pool.
};
#endif
