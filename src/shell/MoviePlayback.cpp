// AI-assisted GR8E69 reconstruction. See docs/research/movie-playback.md.
#include "MoviePlayerAlloc.h"
#include "RcmpSubtitle.h"
#include "Screen.h"

extern int s_iMemClass;
int TLT_FileExists(const char *);
void *TLT_LoadFileNormal(const char *, int *, int);
extern "C" {
int DWI_setclassid(int);
void *DWI_alloc(const char *, int, int);
int DWI_free(void *);
FONT *FONT_create(void *);
void LOCALE_create(void *, int);
void LOCALE_setstate(void *, int, int);
}

inline void *operator new(unsigned int size, const char *name, int heap) {
    return DWI_alloc(name, size, heap);
}

bool CMoviePlayer::SetupSubtitle() {
    if (TLT_FileExists(subtitleTextFile) && TLT_FileExists(subtitleFontFile) &&
        TLT_FileExists(subtitleIndexFile)) {
        void *index = 0;
        int size = 0;
        int saved = DWI_setclassid(s_iMemClass);
        subtitleText = TLT_LoadFileNormal(subtitleTextFile, 0, s_iMemClass);
        subtitleFontData = TLT_LoadFileNormal(subtitleFontFile, 0, s_iMemClass);
        index = TLT_LoadFileNormal(subtitleIndexFile, &size, (int)RCMP::rcmp_sys.field8);
        if (subtitleFontData)
            subtitleFont = FONT_create(subtitleFontData);
        if (subtitleText && index) {
            subtitles = new (RCMP::rcmp_sys) RCMP::AV_SUBTITLE_ARRAY;
            subtitles->Init(index, size);
            int column = WhichLanguageColumn(language);
            LOCALE_create(subtitleText, subtitlesEnabled);
            LOCALE_setstate(subtitleText, 0, column);
            subtitleDisplay = new ("source/shell/rcmpplayer.cpp:276", s_iMemClass) RCMP::VD_SUBTITLE;
            subtitleDisplay->Init(subtitleText, subtitlesEnabled, subtitleFont, 0, subtitles);
            if (CScreen::m_sVideoMode == 1)
                subtitleDisplay->SetScale(0.76f, 1.15f);
            DWI_free(index);
        }
        DWI_setclassid(saved);
        return true;
    }
    return false;
}
