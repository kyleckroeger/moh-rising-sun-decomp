// AI-assisted sound.cpp interfaces and externally owned state. See docs/research/sound-controls.md.
#ifndef GAME_SOUND_CONTROLS_H
#define GAME_SOUND_CONTROLS_H
#include "SoundManager.h"
#include "SoundAmbience.h"

class Moh3SoundEvent {
  public:
    static void InitStaticData();
    static void Pause(bool);
};
extern int g_bDisableSound, SoundHasBeenInitialized, g_bInMultiplayerMode;
extern int g_hAmbientTrack;
extern AmbientStreamSoundEvent gAmbientTrackEvent;
extern unsigned char *g_pUbr, *g_pMpf;
extern float g_sfxVolume, g_musicVolume;
extern int gMusicHandle, gMusicProjectID, gMusicCurEvent;
extern int gMusicBufSize;
extern void *gMusicBuf, *gMusicMap;
extern bool MusicPaused;
extern int g_OneShotBankID, g_OneShotBankHandle, g_OneShotBankPendingID;
extern int g_OneShotLoadState, g_OneShotMemOffset;
extern char g_OneShotBankPendingName[256];
extern unsigned char g_OneShotStreamBuf[51200], g_OneShotMem[471040];

void MUSIC_Start(int, int, int);
void MUSIC_Stop();
bool MUSIC_Pause(bool);
int MUSIC_SetLevel(int);
int MUSIC_SetLatency(int);
int MUSIC_SetVolume(float);
int MUSIC_SendEvent(int);
void MUSIC_Fade(float, int);
void SOUND_SfxPause(bool);
void SOUND_StreamPause(bool);
void UpdateOneShotSoundStatus();
void UnLoadOneShotSound();
void *OneShotMalloc(int);
void err(char *, ...);
void msg(char *, ...);
#endif
