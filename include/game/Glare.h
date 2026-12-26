// AI-assisted reconstruction from GR8E69; see docs/Rendering.md. CGlare's static functions for callers that do not read
// GlareManager.h, which defines the class.
#if !defined(GAME_GLARE_H) && !defined(GAME_GLARE_MANAGER_H)
#define GAME_GLARE_H
class IMovingSceneNode;
class CGlare {
  public:
    static IMovingSceneNode *Create(int, bool);
    static void InitClass();
    static void ShutdownClass();
    static void ResetClass();
};
#endif
