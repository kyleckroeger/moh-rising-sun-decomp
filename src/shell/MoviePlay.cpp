// AI-assisted GR8E69 reconstruction. See docs/research/movie-playback.md.
#include "MoviePlayerAlloc.h"
#include "RcmpSubtitle.h"
#include "Screen.h"
#include "GameSettings.h"
#include "EAGLDraw.h"
#include "GCHWFrame.h"

extern int s_iMemClass;
extern int g_beginEndNestLevel;
extern const MATRIX4 identitymatrix4;
extern "C" {
int DWI_setclassid(int);
void STREAM_setgreedylevel(int, int);
void SYNCTASK_run(int);
void THREAD_yieldticks(int);
}

namespace RCMP {
VIDEO_DRIVER *EAGL_VD_create(DECODER *, FRAME *, EAGL::Device *, EAGL::RenderContext *);
}

static const float center[] __attribute__((section(".rodata.center"))) = {0.5f};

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
        float x = (width - movieWidth * xScale) * center[0];
        float y = (height - movieHeight * yScale) * center[0];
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
