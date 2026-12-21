#ifndef GAME_GAME_H
#define GAME_GAME_H
// AI-assisted GR8E69 reconstruction. See docs/GameLoop.md.
#pragma interface
class Thread;
class Game {
  public:
    Game();
    static Game *GetSingleton();
    virtual ~Game();
    virtual void Init() = 0;
    virtual void DeInit() = 0;
    virtual Thread *GetBackgroundThread() = 0;
};
#endif
