// AI-assisted scoped reconstruction from GR8E69; see docs/Sound.md.
#ifndef GAME_SOUND_EVENTS_H
#define GAME_SOUND_EVENTS_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "SoundEmitter.h"

class SoundEvent {
  public:
    SoundEmitter *emitter; // +0
    Listener *listener;   // +4
    int field_08;
    float field_0c;
    int field_10[3];
    int field_1c;
    // The compiler places the table pointer at +0x20. Names of the unknown
    // fields describe offsets, not recovered parameter meanings.
    SoundEvent() : emitter(0), listener(0), field_08(0), field_1c(0) {
        for (int i = 0; i != 3; ++i)
            field_10[i] = 0;
        field_0c = 0.0f;
    }
    SoundEvent(const SoundEvent &other) {
        *this = other;
        emitter = 0;
        listener = 0;
    }
    SoundEvent &operator=(const SoundEvent &other) {
        emitter = other.emitter;
        listener = other.listener;
        field_08 = other.field_08;
        field_1c = other.field_1c;
        int *out = field_10;
        const int *in = other.field_10;
        for (int i = 3; i != 0; --i)
            *out++ = *in++;
        field_0c = other.field_0c;
        return *this;
    }
    virtual ~SoundEvent() {}
    virtual int SendEvent() = 0;
    virtual int UpdateEvent(unsigned int) { return 0; }
    virtual int EndEvent(unsigned int) { return 0; }
    virtual void SetEmitter(SoundEmitter *value) { emitter = value; }
    virtual void SetListener(Listener *value) { listener = value; }
};

typedef char SoundEventSizeCheck[sizeof(SoundEvent) == 36 ? 1 : -1];
#endif
