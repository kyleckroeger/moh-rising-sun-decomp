// AI-assisted stream entry view. Field names are inferred from playback and status reads.
#ifndef GAME_SOUND_ENTRY_STREAM_H
#define GAME_SOUND_ENTRY_STREAM_H
#pragma interface
#include "SoundManager.h"

extern "C" {
void *BIG_locateentryz(void *, const char *, int, int *, int *);
int SNDSTRM_queuefile(int, int, char *, int);
int SNDSTRM_status(int, int *);
int SNDSTRM_requeststatus(int, unsigned int *);
int SNDSTRM_pitchmult(int, int);
int SNDSTRM_vol(int, int);
int SNDSTRM_purge(int);
int SNDstop(int);
void SNDSYS_leavecritical();
void SNDSYS_entercritical();
}
#endif
