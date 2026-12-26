// AI-assisted scoped reconstruction from GR8E69; see docs/SceneObjects.md.
#ifndef GAME_JAW_CONTROLLER_H
#define GAME_JAW_CONTROLLER_H
// The soldier's embedded jaw controller. Member names are descriptive inferences
// from the reconstructed methods.
enum EJawType { JawTypeUnknown = 0 };
class CJawController {
  public:
    CJawController();
    void Update(float);
    void SetMotionType(EJawType);
    float closeStart; // +0x00; timer value at which the closing phase starts.
    float closeEnd;   // +0x04; timer value above which the jaw is at rest.
    float riseTime;   // +0x08
    float holdTime;   // +0x0c
    float fallTime;   // +0x10
    int cyclesLeft;   // +0x14
    int cycleCount;   // +0x18
    float minValue;   // +0x1c
    float maxValue;   // +0x20
    int previousCode; // +0x24; meaning unknown.
    int currentCode;  // +0x28; meaning unknown.
    float timer;      // +0x2c
    float value;      // +0x30
    float startDelay; // +0x34
    int delaying;     // +0x38
    int type;         // +0x3c
};
typedef char JawControllerSizeCheck[sizeof(CJawController) == 64 ? 1 : -1];
#endif
