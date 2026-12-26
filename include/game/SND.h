#ifndef GAME_SND_H
#define GAME_SND_H

#include "SNDFilter.h"
#include "SNDGlobals.h"
#include "SNDStream.h"
#include "SNDTypes.h"

/* What the game calls in EA's sound library, besides the streams (SNDStream.h) and the system (SNDGlobals.h). Voices, streams and
   the system belong to the sound thread too: calls go between SNDSYS_entercritical and SNDSYS_leavecritical. Negative results are errors. */

extern "C" {
void SNDSYS_add100hzclient(void (*client)(void));
void SNDSYS_remove100hzclient(void (*client)(void));
void SNDSYS_adduserdataclient(void (*client)(void*));
void SNDSYS_removeuserdataclient(void (*client)(void*));
float SNDPROFILE_iopcpu();

/* banks */
int SNDbankadd(int* bank, void* data);            /* 7: only the header is still needed */
int SNDbankheadersize(int bank);
int SNDbankheadercopy(void* buffer, int bank);
int SNDbankremove(int bank);
int SNDBANK_asyncload(char* name, int offset, void* memory, int size, void* (*alloc)(int));
int SNDBANK_asyncdone(void);
void SNDBANK_asyncpriority(int priority);
int SNDBANK_play(int bank, int patch, SNDPLAYOPTS* opts); /* the sound's handle */
int SNDBANK_patchinfo(int bank, int patch, SNDSAMPLEFORMAT* format, SNDSAMPLEATTR* attr, SNDSAMPLEDESC* desc);

/* playing sounds; volumes are 0..127, multipliers 4.12 fixed point, azimuths 1/65536 turns */
int SNDCTRL_filteradd(int handle, SNDFILTERDEF* filter);
int SNDCTRL_getprogvol(int handle);
int SNDvol(int handle, int volume);
int SNDautovol(int handle, int time, int volume); /* time in 1/100 s */
int SNDpitchmult(int handle, int multiplier);
int SNDfxlevel(int handle, int bus, int level);
int SND3dpos(int handle, int azimuth, int distance);
int SNDover(int handle);
int SNDtimeremaining(int handle);                 /* 1/100 s */
int SNDstop(int handle);
void SNDstopall(void);
int SNDmastervol(int volume);
}

#endif
