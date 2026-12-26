// The game's sound calls (sound.cpp). AI-assisted reconstruction from GR8E69; see docs/Sound.md and
// docs/research/sound-controls.md.
#ifndef GAME_SOUND_CONTROLS_H
#define GAME_SOUND_CONTROLS_H
#include "SoundMode.h"

class CAnimObject;
class CBullet;
class CPlayerObject;
class CStaticObject;
class CVector3;

extern int g_bDisableSound;

// Negative results are errors.
int SoundInit(ESoundMode mode);
int SoundClose();
void SoundQuickRestart();
void SoundDisable(bool disabled);
int IsSoundDisabled();
void SOUND_PauseAll(bool pause);
void SOUND_SfxPause(bool pause);
void SOUND_StreamPause(bool pause);
int SoundSetMasterVolume(int level); // 0 to 127
void SoundSetVolumes(float effects, float music);
void SoundGetVolumes(float &effects, float &music);
void SoundSync();

// A level's sounds. The one-shot bank is one of several that a mission switches between.
void InitLevelSoundModules(int level, int variant);
void LoadLevelSoundModules(int level, int variant);
void UnloadLevelSoundModules();
int SoundLoadBank(unsigned char *data);
void LoadOneShotSound(int id, int level, int variant);
void LoadOneShotSoundMem(int id, char *data);
void ResetOneShotBank(); // see sound.cpp
void UnLoadOneShotSound();
void UpdateOneShotSoundStatus();
void *OneShotMalloc(int bytes);
void SoundGetOneShotBankID(int &id);

void AmbientTrack_Stop(); // see sound.cpp
void AmbientTrack_Select(int track);
void AmbientTrack_Volume(float volume);
void AmbientTrack_SetLocation(const CVector3 *location); // null: it stays with the player
void SoundGetAmbientTrackEvent(int &track);

// Azimuths are 1/65536 turns from the player's direction.
unsigned short GetAzimuth(const CVector3 &position, const CPlayerObject *player);
void GetAzimuthAndDistance(const CVector3 &position, const CPlayerObject *player, unsigned short *azimuth,
                           unsigned short *distance);
float GetStaticObjSpeed(CStaticObject *object);
float GetStaticObjSpeedRelativeToPlayer(CStaticObject *object);

int PlayScriptedSoundFromCode(char *name);
void PlayEnemyMovement(unsigned short code, int offset, CAnimObject *object);
void PlayAnimTriggeredSound(int alias, CAnimObject *object);
void PlayReloadSound(int weapon, CAnimObject *object);
void PlayImpactSound(unsigned short surface, unsigned short type, const CVector3 &position, bool local);
void PlayBackgroundImpactSound(CBullet *bullet, int surface);
int PlayBulletWhiz(const CVector3 &position, const CVector3 &velocity, CPlayerObject *player);

void MUSIC_Start(int level, int latency, int node);
void MUSIC_Stop();
bool MUSIC_Pause(bool pause);
int MUSIC_SetLevel(int level);
int MUSIC_SetLatency(int latency);
int MUSIC_SetVolume(float volume);
int MUSIC_SendEvent(int event);
void MUSIC_Fade(float volume, int time);
void SoundGetMusicEventID(int &id);

#endif
