// AI-assisted scoped reconstruction from GR8E69; see docs/SceneObjects.md. The fade every static object and soldier
// embeds. Method names are original; member names are descriptive.
#ifndef GAME_OBJECT_FADE_H
#define GAME_OBJECT_FADE_H
class CObjectFadeManager {
  public:
    CObjectFadeManager();
    void StartFadeOut(float, float);
    void StartFadeIn(float, float);
    float FadeValue() const;
    int AreFading();
    void Update(float);
    int HalfDone();
    float GetShadowAlphaScale();

    int state;   // 0 idle, 1 fading in, 2 fading out.
    float time;  // +0x04
    float duration;
    float delay; // +0x0c: fraction of the duration before the fade starts.
};
typedef char ObjectFadeSizeCheck[sizeof(CObjectFadeManager) == 16 ? 1 : -1];
#endif
