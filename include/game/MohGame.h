#ifndef GAME_MOH_GAME_H
#define GAME_MOH_GAME_H
// AI-assisted GR8E69 reconstruction. See docs/GameLoop.md.
#pragma interface
#include "Game.h"
#include "Thread.h"

class MohGame : public Game {
  public:
    MohGame();
    virtual ~MohGame();
    void Init();
    void DeInit();
    Thread *GetBackgroundThread();

  private:
    Thread background;
};
extern MohGame g_MohGame;
typedef char MohGameStorage[sizeof(MohGame) == 956 ? 1 : -1];
#endif
