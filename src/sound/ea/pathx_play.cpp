// The pathx layer: queuing a file or playing a bank patch on a track, then hold, fade, volume,
// pause and stop, each forwarded to the track's sound or stream. PATHX_pause sets the pitch
// multiplier to zero and keeps the play settings' pitch in the track.
#include "PathxTrack.h"

#include "SoundControls.h"

// AI-assisted additions from GR8E69. See docs/research/sound-controls.md.
#ifdef DECOMP_COMPARE
extern "C" int PATHX_status(int track, int *elapsed, int *remaining) {
    int status[4];
    unsigned int request[4];
    SNDSAMPLEATTR attributes;
    SNDSAMPLEDESC desc;
    SNDSAMPLEFORMAT format;
    *elapsed = -1;
    *remaining = -1;
    if (pathxinfo[track].stream < 0) return -8;
    if (pathxinfo[track].isSound) {
        if (pathxinfo[track].patch < 0) return -8;
        int err = SNDBANK_patchinfo(pathxinfo[track].stream, pathxinfo[track].patch,
                                    &format, &attributes, &desc);
        if (err < 0) return err;
        SNDSYS_entercritical();
        *remaining = SNDtimeremaining(pathxinfo[track].handle);
        SNDSYS_leavecritical();
        if (*remaining < 0) return *remaining;
        *remaining *= 10;
        *elapsed = (int)(((float)desc.samples / format.rate) * 1000.0f) - *remaining;
        return pathxinfo[track].handle;
    }

    SNDSYS_entercritical();
    int err = SNDSTRM_status(pathxinfo[track].stream, status);
    if (err >= 0) err = SNDSTRM_requeststatus(status[1], request);
    SNDSYS_leavecritical();
    if (err < 0) return err;
    *elapsed = request[1];
    *remaining = request[2];
    return status[1];
}
#endif

extern "C" int PATHX_queuefile(int track, int user, char* name, int size, int volume, int start, int purge) {
    int result;
    if (volume >= 0) {
        pathxinfo[track].opts.volume = volume;
        PATHX_volume(track, volume);
    }
    if (pathxinfo[track].isSound) {
        if (start < 0)
            start = 0;
        pathxinfo[track].patch = size + start - 1;
        SNDSYS_entercritical();
        result = SNDBANK_play(pathxinfo[track].stream, pathxinfo[track].patch, &pathxinfo[track].opts);
        SNDSYS_leavecritical();
        pathxinfo[track].handle = result;
    } else {
        if (purge)
            SNDSTRM_purge(pathxinfo[track].stream);
        result = SNDSTRM_queuefile(pathxinfo[track].stream, user, name, size << 2);
        pathxinfo[track].request = result;
    }
    return result;
}

extern "C" void PATHX_modifyhold(int track, int hold) {
    if (!pathxinfo[track].isSound)
        SNDSTRM_modifyhold(pathxinfo[track].request, hold);
}

extern "C" int PATHX_fade(int track, int volume, int time) {
    int result;
    SNDSYS_entercritical();
    pathxinfo[track].requestedVolume = volume;
    if (pathxinfo[track].isSound)
        result = SNDautovol(pathxinfo[track].handle, time / 10, volume);
    else
        result = SNDSTRM_autovol(pathxinfo[track].stream, time, volume);
    SNDSYS_leavecritical();
    return result;
}

extern "C" int PATHX_volume(int track, int volume) {
    int current;
    int result = 0;
    SNDSYS_entercritical();
    if (pathxinfo[track].isSound)
        current = SNDCTRL_getprogvol(pathxinfo[track].handle);
    else
        current = SNDSTRM_getprogvol(pathxinfo[track].stream);
    if (pathxinfo[track].requestedVolume < 0 || pathxinfo[track].requestedVolume == current) {
        pathxinfo[track].requestedVolume = -1;
        if (current != volume && volume >= 0 && current >= 0) {
            if (pathxinfo[track].isSound)
                SNDvol(pathxinfo[track].handle, volume);
            else
                SNDSTRM_vol(pathxinfo[track].stream, volume);
        }
    } else {
        result = -8;
    }
    SNDSYS_leavecritical();
    return result;
}

extern "C" int PATHX_pause(int track, int pause) {
    int pitch;
    if (pause) {
        pathxinfo[track].pitch = pathxinfo[track].opts.pitch;
        pitch = 0;
    } else {
        pitch = pathxinfo[track].pitch;
    }
    SNDSYS_entercritical();
    if (pathxinfo[track].isSound)
        SNDpitchmult(pathxinfo[track].handle, pitch);
    else
        SNDSTRM_pitchmult(pathxinfo[track].stream, pitch);
    SNDSYS_leavecritical();
    return 0;
}

extern "C" int PATHX_stop(int track) {
    SNDSYS_entercritical();
    if (pathxinfo[track].isSound)
        SNDstop(pathxinfo[track].handle);
    else
        SNDSTRM_purge(pathxinfo[track].stream);
    SNDSYS_leavecritical();
    return 0;
}

// The following literals directly follow the PATHX_status constants in sound.cpp.
extern SNDPLAYOPTS gMusicOpts;
extern "C" {
int PATH_addmapfile(void *);
int PATH_overheadtrack(int, int);
int PATH_createtrack(unsigned int, int, char *, int, SNDPLAYOPTS *, int, int, void *, int);
void *DWI_alloc(const char *, int, int);
char *strncpy(char *, const char *, unsigned int);
}

static void music_Init(const char *file, int track) {
    if (g_bDisableSound) return;
    gMusicProjectID = PATH_addmapfile(g_pMpf);
    if (gMusicProjectID < 0) err("PATH_addmapfile failed %d", gMusicProjectID);

    int bytes = PATH_overheadtrack(2, 100) + gMusicBufSize;
    gMusicBuf = DWI_alloc("source/sound/sound.cpp:1899", bytes, 1024);
    if (!gMusicBuf) err("Can't alloc music streaming buffer of size %d", bytes);

    SNDplaysetdef(&gMusicOpts);
    gMusicOpts.short8 = 0;
    gMusicOpts.volume = (int)(g_musicVolume * 127.0f);
    char name[256];
    strncpy(name, file, sizeof(name));
    unsigned int mask = 0x10000000u | (0x01000000u << gMusicProjectID);
    gMusicHandle = PATH_createtrack(mask, track, name, 750, &gMusicOpts, 2, 100, gMusicBuf, bytes);
    if (gMusicHandle < 0) err("Failed creating music track (%d)", gMusicHandle);
    else msg("track created 0x%x\n", gMusicHandle);
    MUSIC_Stop();
}
