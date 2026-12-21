// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerAudioConfig : public PackageHandler {
  public:
    HandlerAudioConfig();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    void Revert();
    float savedSfxVolume;   // +0x50
    float savedMusicVolume; // +0x54
    int soundFormat;        // +0x58
    int subtitles;          // +0x5c
    CVolumeKnobs knobs;     // +0x60
    int confirmed;          // +0xa0; when clear, setting the screen up reverts it.
};
