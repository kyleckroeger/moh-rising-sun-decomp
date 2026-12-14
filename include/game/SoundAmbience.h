// AI-assisted scoped reconstruction from GR8E69; see docs/Sound.md.
#ifndef GAME_SOUND_AMBIENCE_H
#define GAME_SOUND_AMBIENCE_H
#include "Moh3SoundEvents.h"

void SoundGetVolumes(float &, float &);
void SoundGetOneShotBankID(int &);
void SoundGetAmbientTrackEvent(int &);
void SoundGetMusicEventID(int &);
void AmbientTrack_Select(int);
void AmbientTrack_Volume(float);
void AmbientTrack_SetLocation(const CVector3 *);

#endif
