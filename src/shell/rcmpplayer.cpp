// rcmpplayer.cpp: the movie player over the RCMP decoder: its heap, subtitles and playback loop. Class and method names
// come from the symbol table; the member names and their use are inferred from this code.
// See docs/research/movie-playback.md.
#include <stdio.h>
#include <string.h>
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "AvPlayer.h"
#include "VideoDriver.h"
#include "MoviePlayer.h"
#include "MoviePlayerAlloc.h"
#include "profile.h"
#include <map>
#include "RcmpSubtitle.h"
#include "Screen.h"
#include "GameSettings.h"
#include "EAGLDraw.h"
#include "GCHWFrame.h"

extern "C" {
void *DWI_alloc(const char *, int, int);
void *DWI_allocalign(const char *, unsigned int, int, int);
int DWI_free(void *);
int DWI_setclassid(int);
int MEMCLASS_getfree();
int MEMCLASS_create(int index, const char *name, void *address, int size, int arg4, int alignment, int arg6, bool sentinel, bool named, bool locked);
int MEMCLASS_remove(int index);
FONT *FONT_create(void *);
void FONT_destroy(void *);
void LOCALE_create(void *, int);
void LOCALE_setstate(void *, int, int);
void STREAM_setgreedylevel(int, int);
void SYNCTASK_run(int);
void THREAD_yieldticks(int);
}
int TLT_FileExists(const char *);
void *TLT_LoadFileNormal(const char *, int *, int);
void TLT_ForceLoadFileNormalLocked(bool);
void ClearTimer();

namespace RCMP {
VIDEO_DRIVER *EAGL_VD_create(DECODER *, FRAME *, EAGL::Device *, EAGL::RenderContext *);
}

inline void *operator new(unsigned int size, const char *name, int heap) { return DWI_alloc(name, size, heap); }

extern int g_beginEndNestLevel;
extern const MATRIX4 identitymatrix4;

CMoviePlayer *g_pMoviePlayer = 0;
static int s_iMemClass; // The memory class the decoder allocates from while a movie plays.

// The decoder's allocator aligns to 32 bytes and offsets the result by the caller's value.
void *RCMPAlloc(const char *label, int size, int alignment, int offset, int flags) {
    char *block;
    if (s_iMemClass)
        block = (char *)DWI_allocalign(label, size, alignment, s_iMemClass | flags);
    else
        block = (char *)DWI_allocalign("source/shell/rcmpplayer.cpp:79", size, 32, 1024);
    return block + offset;
}

// The original tests s_iMemClass and makes the same call on both paths. The if/else with identical
// arms is inferred: it is the plain form that keeps the test the binary performs.
int RCMPFree(void *block) {
    block = (void *)((unsigned int)block & ~31);
    if (s_iMemClass)
        DWI_free(block);
    else
        DWI_free(block);
    return 1;
}

void SetupSpecificHeap(void *memory, int size) {
    if (memory) {
        s_iMemClass = MEMCLASS_getfree();
        MEMCLASS_create(s_iMemClass, "RCMP", memory, size, 64, 64, 0, false, false, true);
    } else {
        s_iMemClass = 0;
    }
}

void ReleaseSpecificHeap() {
    if (s_iMemClass) {
        MEMCLASS_remove(s_iMemClass);
        s_iMemClass = 0;
    }
}

void CMoviePlayer::SetMemory(void *memory, int size) {
    SetupSpecificHeap(memory, size);
    name = 0;
    unknown128 = 0;
    callback = 0;
    display = 0;
    player = 0;
    frame = 0;
    subtitleText = 0;
    unknown11c = 0;
    subtitleFont = 0;
    subtitleFontData = 0;
    subtitles = 0;
    subtitleDisplay = 0;
    RCMP::rcmp_sys.allocate = RCMPAlloc;
    RCMP::rcmp_sys.release = RCMPFree;
    RCMP::rcmp_sys.field8 = (void *)s_iMemClass;
}

void CMoviePlayer::CleanMemory() {
    if (display) {
        delete display;
        display = 0;
    }
    if (player) {
        delete player;
        player = 0;
    }
    if (subtitleText) {
        DWI_free(subtitleText);
        subtitleText = 0;
    }
    if (subtitleFont) {
        FONT_destroy(subtitleFont);
        subtitleFont = 0;
    }
    if (subtitleFontData) {
        DWI_free(subtitleFontData);
        subtitleFontData = 0;
    }
    if (subtitleDisplay) {
        delete subtitleDisplay;
        subtitleDisplay = 0;
    }
    if (subtitles) {
        delete subtitles;
        subtitles = 0;
    }
    name = 0;
    unknown128 = 0;
    callback = 0;
    frame = 0;
    ReleaseSpecificHeap();
}

int CMoviePlayer::WhichLanguageColumn(int language) {
    switch (language) {
    case 0:
    case 1:
        return 0;
    case 5:
        return 1;
    case 4:
        return 2;
    case 3:
        return 5;
    case 6:
        return 6;
    case 7:
        return 7;
    case 8:
        return 8;
    case 2:
        return 4;
    }
    return 0;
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

RCMP::AV_SUBTITLE *CMoviePlayer::GetSubtitle() {
    if (subtitles) {
        float at = time;
        if (CScreen::m_sVideoMode == 1)
            at *= 1.19999993f;
        return subtitles->FindSubtitle((unsigned int)at);
    }
    return 0;
}

bool CMoviePlayer::Play(char *filename, bool (*poll)(CMoviePlayer *)) {
    int saved = DWI_setclassid(s_iMemClass);
    bool done = false;
    bool result = true;
    EAGL::DrawTextured overlay;
    frame = 0;
    int delay = 33;
    if (CScreen::m_sVideoMode == 1)
        delay = 40;
    name = filename;
    callback = poll;
    overlay.Init();
    EAGL::Device *device = EAGL::Device::Get();
    EAGL::RenderContext *context = device->GetCurrentRenderContext();
    EAGL::ViewPort *view = context->NewViewPort();
    float width = 0.0f, height = 0.0f;
    context->GetSize(width, height);
    view->SetViewMatrix(identitymatrix4);
    view->SetShape(0.0f, 0.0f, width, height, 0.0f, 1.0f);
    view->SetOrthographicScreenSpace(0.0f, 200.0f);

    player = new (RCMP::rcmp_sys) RCMP::AV_PLAYER(name, 0x80000, 0, 0x10000,
                                                   RCMP::AV_PLAYER::LOAD_STREAM, RCMP::AV_PLAYER::SOUND_ON);
    STREAM_setgreedylevel(player->m_stream, 0x40000);
    frame = player->GetFirstFrame(1, delay);
    if (frame) {
        SCoreGameSettings *settings = g_GameSettings.profile;
        player->SetVol((int)(settings->profiles[settings->profileIndex[0]].volumeA * 127.0f));
        player->Pause();
        SetSpeed(0.0f);
        FrameImage *image = ((FrameView *)frame)->image;
        float movieWidth = image->width;
        float movieHeight = image->height;
        float xScale = width / movieWidth;
        float yScale = height / movieHeight;
        if (!(xScale >= yScale)) {
            yScale = xScale;
            if (CScreen::m_sVideoMode == 1)
                yScale *= 1.15f / 0.76f;
        } else {
            xScale = yScale;
            if (CScreen::m_sVideoMode == 1)
                xScale *= 0.76f / 1.15f;
        }
        float x = (width - movieWidth * xScale) * 0.5f;
        float y = (height - movieHeight * yScale) * 0.5f;
        display = RCMP::EAGL_VD_create(player->m_decoder, frame, device, context);
        display->SetPosition(x, y, 0.0f);
        display->SetScale(xScale, yScale);
        player->UnPause();
        SetSpeed(1.0f);
        player->SetSubtitle(subtitles);
        DWI_setclassid(saved);
        context->EndFrame();
        --g_beginEndNestLevel;
        time = 0.0f;
        while (!done) {
            if (frame) {
                context->BeginFrame();
                ++g_beginEndNestLevel;
                view->BeginView();
                view->ClearViewPort((EAGL::ClearFlags)7);
                display->Draw(frame);
                if (subtitleDisplay)
                    subtitleDisplay->Draw(&overlay, GetSubtitle());
                view->EndView();
                context->EndFrame();
                --g_beginEndNestLevel;
            }
            if (callback && !callback(this)) {
                done = true;
                result = false;
            }
            SYNCTASK_run(0);
            THREAD_yieldticks(1);
            if (player->IsTimeForDecode()) {
                display->CompleteDraw();
                time = player->m_time;
                frame = player->GetFrame(time);
            }
            if (!frame)
                done = true;
        }
        context->BeginFrame();
        ++g_beginEndNestLevel;
    } else {
        DWI_setclassid(saved);
    }
    context->DeleteViewPort(view);
    return result;
}

void CMoviePlayer::SetSpeed(float) {}

void CMoviePlayer::InitClass() {
    RCMP::rcmp_sys.SetREALDefaults();
}

CMoviePlayer::CMoviePlayer() {
    subtitlesRequested = 0;
    allowSkip = 1;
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
