// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundControls.h"

#include "SndSystem.h"

enum ESoundMode { SoundMode_1 = 1, SoundMode_2 = 2 };
struct SNDUSERDATACBINFO;
void _userdata_client(SNDUSERDATACBINFO *);
extern unsigned char SoundBankHeapStart[], SoundBankHeapSize[];
unsigned char gSndStreamBuf[0x28000];
extern "C" unsigned int OSGetSoundMode();
extern "C" void SNDSYS_adduserdataclient(void *);
extern "C" int SNDBANK_asyncpriority(int);

int SoundInit(ESoundMode mode) {
    if (g_bDisableSound) return -11;
    Snd::System::VectorToReal();
    Snd::System::SetMaxBanks(8);
    Snd::Memory::SetHeapFastRam((void *)0x70000000, 0x4000);
    Snd::System::SetSndLoadsIopModules(false);
    Snd::System::SetVoices(Snd::Device_Main, 12);
    if (OSGetSoundMode() == 1) {
        if (mode == SoundMode_2) Snd::System::SetOutputMode(Snd::OutputMode_8);
        else if (mode == SoundMode_1) Snd::System::SetOutputMode(Snd::OutputMode_1);
    } else {
        Snd::System::SetOutputMode(Snd::OutputMode_0);
    }
    Snd::Memory::SetHeap(Snd::Device_Main, SoundBankHeapStart, (int)SoundBankHeapSize);
    Snd::System::Init(0x80307);
    if (!SoundHasBeenInitialized) {
        g_SoundMan.InitStreams(gSndStreamBuf, sizeof(gSndStreamBuf), 2);
        SNDSYS_adduserdataclient((void *)_userdata_client);
        SoundHasBeenInitialized = 1;
        Moh3SoundEvent::InitStaticData();
        SNDBANK_asyncpriority(110);
    }
    return 0;
}
