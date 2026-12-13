// AI-assisted stream entry view. Field names are inferred from playback and status reads.
#ifndef GAME_SOUND_ENTRY_STREAM_H
#define GAME_SOUND_ENTRY_STREAM_H
#pragma interface
#include "SoundManager.h"

class SoundEntryStream : public SoundEntry {
  public:
    int stream;
    unsigned int requestState, remainingMs;
    int fileOffset, nextHandle, field_ec;

    SoundEntryStream();
    SoundEntryStream(const SoundEntryStream &);
    virtual ~SoundEntryStream();
    virtual int GetTypeID() const;
    virtual int Play();
    virtual void Clone(SoundEntry *) const;
    virtual void UpdatePlayStatus();
    virtual int IsFinished();
    virtual void SetFade(float, float, bool);
    virtual int CheckFade();
    virtual int Stop();
    virtual void SetNormSndVol(float);
    virtual void SetSndPitch(int);
    void SetUnPauseVolumes(float);
};
typedef char StreamEntryViewSize[sizeof(SoundEntryStream) == 0xf0 ? 1 : -1];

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
