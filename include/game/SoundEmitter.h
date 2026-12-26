// AI-assisted scoped reconstruction from GR8E69; see docs/Sound.md.
#ifndef GAME_SOUND_EMITTER_H
#define GAME_SOUND_EMITTER_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif

class Listener;

// Slot order follows the original tables. The two opaque pointer return types
// below are ABI views; their original pointee types remain unknown.
class SoundEmitter {
  public:
    virtual ~SoundEmitter() {}
    virtual void Clone(SoundEmitter *) const = 0;
    virtual float GetDistance() const = 0;
    virtual int GetAzimuth() const = 0;
    virtual void *GetObjRef() const = 0;
    virtual int GetType() = 0;
    virtual void *GetFilterDef() const { return 0; }
};

typedef char SoundEmitterSizeCheck[sizeof(SoundEmitter) == 4 ? 1 : -1];
#endif
