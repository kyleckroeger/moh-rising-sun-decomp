// AI-assisted reconstruction from GR8E69. The motion blur fade: a ramp up to an amount, a hold and a ramp down.
#ifndef GAME_MOTION_BLUR_H
#define GAME_MOTION_BLUR_H
namespace MotionBlur {
void SetFrameBlur(float, float, float, float);
void StopFrameBlur();
void Update(float);
void Pause();
}
#endif
