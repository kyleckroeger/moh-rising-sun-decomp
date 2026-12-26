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
    SoundEvent();
    SoundEvent(const SoundEvent &);
    SoundEvent &operator=(const SoundEvent &);
    virtual ~SoundEvent() {}
    virtual int SendEvent() = 0;
    virtual int UpdateEvent(unsigned int);
    virtual int EndEvent(unsigned int);
    virtual void SetEmitter(SoundEmitter *);
    virtual void SetListener(Listener *);
};

class SoundAliasEvent : public SoundEvent {
  public:
    unsigned int alias; // +0x24; passed to cSoundMan::GetSoundEntries.
    SoundAliasEvent();
#ifdef GAME_WHOLE_FILE
    virtual ~SoundAliasEvent() {}
#else
    virtual ~SoundAliasEvent();
#endif
    virtual int SendEvent();
};

typedef char SoundEventSizeCheck[sizeof(SoundEvent) == 36 ? 1 : -1];
typedef char SoundAliasEventSizeCheck[sizeof(SoundAliasEvent) == 40 ? 1 : -1];
#endif
