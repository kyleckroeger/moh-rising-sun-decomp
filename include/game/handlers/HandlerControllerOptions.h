// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerControllerOptions : public PackageHandler {
  public:
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    int crosshairs;         // +0x50
    int vibrate;            // +0x54
    int grenadeCook;        // +0x58
    int invertY;            // +0x5c
    float analogSensitivity; // +0x60
    float turnSpeed;        // +0x64
    CSlider sensitivitySlider; // +0x68
    CSlider turnSpeedSlider;   // +0x88
    int player;             // +0xa8
};
