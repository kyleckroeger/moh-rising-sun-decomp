// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "ShellManager.h"
#include "GameSettings.h"
#include "SoundEvents.h"
#include "StringCRC.h"


inline SoundEvent::SoundEvent() : emitter(0), listener(0), field_08(0), field_1c(0) {
    int i = 3;
    int zero = 0;
    int *p = field_10;
    for (; i != 0; --i)
        *p++ = zero;
    field_0c = 0.0f;
}
inline SoundAliasEvent::SoundAliasEvent() : SoundEvent(), alias(0) {}
inline SoundAliasEvent::~SoundAliasEvent() {}
static inline void SetAlias(SoundAliasEvent &event, const char *name) { event.alias = GetStringCRC(name); }

void ShellManager::PlayShellSound(EShellSoundType type) {
    SoundAliasEvent sound;
    if (g_GameFlow.levelIsShell) {
        switch ((int)type) {
        case 0: SetAlias(sound, "ToggleOff"); break;
        case 1: SetAlias(sound, "ToggleOn"); break;
        case 2: SetAlias(sound, "ProjectorOn"); break;
        case 3: SetAlias(sound, "ProjectorScreenUp"); break;
        case 4: SetAlias(sound, "CodeAccept"); break;
        case 5: SetAlias(sound, "CodeReject"); break;
        case 6: SetAlias(sound, "SliderUp"); break;
        case 7: SetAlias(sound, "SliderDown"); break;
        case 8: SetAlias(sound, "PaperPU"); break;
        case 9: SetAlias(sound, "DrumBack"); break;
        case 10: SetAlias(sound, "DrumMvmt"); break;
        case 11: SetAlias(sound, "DrumSelect"); break;
        case 14: SetAlias(sound, "TypeKey"); break;
        case 15: SetAlias(sound, "TypeKeyBack"); break;
        case 16: SetAlias(sound, "TypeKeyEnd"); break;
        default: return;
        }
    } else {
        switch ((int)type) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 10:
        case 15:
            SetAlias(sound, "MenuSelect");
            break;
        case 9:
        case 11:
        case 14:
        case 16:
            SetAlias(sound, "Pause");
            break;
        default:
            return;
        }
    }
    sound.SendEvent();
}
