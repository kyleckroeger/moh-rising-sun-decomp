// AI-assisted reconstruction from GR8E69; see docs/Animation.md. What a choreographer runs when an animation state ends.
#ifndef GAME_EALA_TASK_H
#define GAME_EALA_TASK_H
#pragma interface // Pure virtual only, so no source file would otherwise own the table.
namespace EALA {
class Task {
  public:
    virtual void Execute() = 0;
};
}
#endif
