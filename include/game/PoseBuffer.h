// AI-assisted reconstruction of the character animation scratch poses; see docs/Animation.md.
#ifndef GAME_POSE_BUFFER_H
#define GAME_POSE_BUFFER_H
namespace EALA {
namespace Character {
// A scratch pose taken from a small pool for the length of a blend.
class PoseBuffer {
  public:
    PoseBuffer();
    ~PoseBuffer();
    static float *Output();
    float *pose; // +0x00
};
} // namespace Character
} // namespace EALA
#endif
