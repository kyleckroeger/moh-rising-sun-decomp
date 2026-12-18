// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundManager.h"

extern "C" void SNDSYS_entercritical();
extern "C" void SNDSYS_leavecritical();

static const float muted[] __attribute__((section(".rodata.muted"), aligned(4))) = {0.0f};

void cSoundMan::ServiceStreams() {
    dwi::list<SoundEntryStream *> storage;
    storage.reserve(10);
    dwi::list<SoundEntryStream *> &streams = storage;
    schedule.GetAllStreams(streams);
    for (dwi::list<SoundEntryStream *>::iterator it = storage.begin(); it != storage.end(); it++)
        (*it)->UpdatePlayStatus();
}

void cSoundMan::PauseBankSounds(bool pause) {
    dwi::list<SoundEntryBank *> storage;
    storage.reserve(150);
    dwi::list<SoundEntryBank *> &banks = storage;
    schedule.GetAllBankSounds(banks);
    SNDSYS_entercritical();
    for (dwi::list<SoundEntryBank *>::iterator it = storage.begin(); it != storage.end(); it++) {
        SoundEntryBank *bank = *it;
        if (pause == true) {
            bank->SetNormSndVol(muted[0]);
            bank->SetSndPitch(0);
        } else {
            if (bank->field_04 != 1) {
                bank->SetVolume(bank->volume);
                bank->SetPitch(bank->pitch);
            }
            bank->SetNormSndVol(bank->currentVolume);
            bank->SetSndPitch(bank->pitch);
        }
    }
    SNDSYS_leavecritical();
    paused = pause;
}
