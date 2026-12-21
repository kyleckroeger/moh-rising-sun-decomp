// AI-assisted GR8E69 reconstruction. See docs/research/movie-playback.md.
#include "MoviePlayer.h"
#include "RcmpSubtitle.h"
#include "Screen.h"

static const float palRate[] __attribute__((section(".rodata.palRate"))) = {1.19999993f};

RCMP::AV_SUBTITLE *CMoviePlayer::GetSubtitle() {
    if (subtitles) {
        float at = time;
        if (CScreen::m_sVideoMode == 1)
            at *= palRate[0];
        return subtitles->FindSubtitle((unsigned int)at);
    }
    return 0;
}
