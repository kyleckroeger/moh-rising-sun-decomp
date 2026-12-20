// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "StartupStorage.h"
#include "SoundManager.h"
#include "SoundEventInit.h"
#include "Color.h"
#include "CVector3.h"

extern AmbientStreamSoundEvent gAmbientTrackEvent;
extern CColor _subtitle_rgb[3];
extern CVector3 g_ambientSourcePos;

inline AmbientStreamSoundEvent::AmbientStreamSoundEvent()
    : field_3c(70), field_3e(70), field_40(-12), selectedTrack(0), currentTrack(0) {}

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (StartupStorage(g_SoundMan)) cSoundMan;
        new (StartupStorage(gAmbientTrackEvent)) AmbientStreamSoundEvent;
        CColor *color = _subtitle_rgb;
        new (StartupStorage(*color)) CColor(255, 255, 255, 128);
        ++color;
        new (StartupStorage(*color)) CColor(255, 255, 0, 128);
        ++color;
        new (StartupStorage(*color)) CColor(0, 255, 0, 128);
        new (StartupStorage(g_ambientSourcePos)) CVector3(0.0f, 0.0f, 0.0f);
    }
}
