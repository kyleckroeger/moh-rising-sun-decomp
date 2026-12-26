// VolumeKnobs.cpp: the two volume sliders. Names come from the symbol table; which knob is which follows
// SoundGetVolumes's parameter names, themselves inferred.
#include "FEString.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "VolumeKnobs.h"
#include "ShellManager.h"

void SoundGetVolumes(float &, float &);
void SoundSetVolumes(float, float);

void CVolumeKnobs::Setup(EVolumeKnob knob, FEObject *object) {
    float sfx, music;
    SoundGetVolumes(sfx, music);
    if (knob == VolumeKnobMusic) {
        musicSlider.Initialize(object);
        musicSlider.SetValue(music);
    } else {
        sfxSlider.Initialize(object);
        sfxSlider.SetValue(sfx);
    }
}

void CVolumeKnobs::Increase(EVolumeKnob knob) {
    float sfx, music;
    SoundGetVolumes(sfx, music);
    float *volume = &sfx;
    if (knob == VolumeKnobMusic)
        volume = &music;
    *volume += 0.1f;
    if (!(*volume <= 1.0f))
        *volume = 1.0f;
    else
        g_Shell.PlayShellSound((EShellSoundType)6);
    SoundSetVolumes(sfx, music);
    if (knob == VolumeKnobMusic)
        musicSlider.SetValue(*volume);
    else
        sfxSlider.SetValue(*volume);
}

void CVolumeKnobs::Decrease(EVolumeKnob knob) {
    float sfx, music;
    SoundGetVolumes(sfx, music);
    float *volume = &sfx;
    if (knob == VolumeKnobMusic)
        volume = &music;
    *volume -= 0.1f;
    if (!(*volume >= 0.0f))
        *volume = 0.0f;
    else
        g_Shell.PlayShellSound((EShellSoundType)7);
    SoundSetVolumes(sfx, music);
    if (knob == VolumeKnobMusic)
        musicSlider.SetValue(*volume);
    else
        sfxSlider.SetValue(*volume);
}
