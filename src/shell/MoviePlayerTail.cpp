// A fragment of the original rcmpplayer.cpp: the movie player's heap setup and teardown, language
// column lookup, construction and the subtitle file names. Class and method names come from the symbol
// table; the member names and their use are inferred from this code.
#include "MoviePlayer.h"
#include <stdio.h>
#include <string.h>

extern "C" int DWI_free(void *);
extern "C" void FONT_destroy(void *);
extern int s_iMemClass;
void *RCMPAlloc(const char *, int, int, int, int);
int RCMPFree(void *);
void SetupSpecificHeap(void *, int);
void ReleaseSpecificHeap();
void TLT_ForceLoadFileNormalLocked(bool);
void ClearTimer();

extern CMoviePlayer *g_pMoviePlayer;

void CMoviePlayer::SetSpeed(float) {}

void CMoviePlayer::InitClass() {
    RCMP::rcmp_sys.SetREALDefaults();
}

CMoviePlayer::CMoviePlayer() {
    subtitlesRequested = 0;
    unknown0 = 1;
    g_pMoviePlayer = this;
}

CMoviePlayer::~CMoviePlayer() {
    g_pMoviePlayer = 0;
}

void CMoviePlayer::SetupSubtitle(bool enable, char *textFile, char *fontFile, char *unknownFile, char *indexFile, int language) {
    subtitlesEnabled = enable;
    sprintf(subtitleTextFile, "%s", textFile);
    char *font = subtitleFontFile;
    sprintf(font, "%s", fontFile);
    sprintf(subtitleUnknownFile, "%s", unknownFile);
    sprintf(subtitleIndexFile, "%s", indexFile);
    this->language = language;
    subtitlesRequested = 1;
    const char *fontExtension = "gfn";
    char *extension = strrchr(font, '.');
    if (extension && *extension && *++extension)
        strcpy(extension, fontExtension);
}

bool CMoviePlayer::PlayMovie(void *memory, int size, char *name, bool (*callback)(CMoviePlayer *)) {
    SetMemory(memory, size);
    if (subtitlesRequested) {
        TLT_ForceLoadFileNormalLocked(true);
        SetupSubtitle();
        TLT_ForceLoadFileNormalLocked(false);
    }
    bool result = Play(name, callback);
    CleanMemory();
    ClearTimer();
    return result;
}
