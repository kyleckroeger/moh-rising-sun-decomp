// The event that plays an alias (SoundAliasEvent.cpp). AI-assisted reconstruction from GR8E69; see docs/Sound.md.
#ifndef GAME_SOUND_ALIAS_EVENT_H
#define GAME_SOUND_ALIAS_EVENT_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "SoundEvents.h"

class SoundAliasEvent : public SoundEvent {
  public:
    unsigned int alias; // +0x24; passed to cSoundMan::GetSoundEntries.
    SoundAliasEvent() : alias(0) {}
    virtual ~SoundAliasEvent() {}
    virtual int SendEvent();
};

typedef char SoundAliasEventSizeCheck[sizeof(SoundAliasEvent) == 40 ? 1 : -1];
#endif
