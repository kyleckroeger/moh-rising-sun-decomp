// AI-assisted GR8E69 reconstruction. See docs/Loading.md#toilet.
#include "Toilet.h"

// Callbacks are file-local in toilet.cpp. Their declarations here resolve
// against file record 2188, including the callbacks still in original code.
typedef int (*ToiletLoadState)();
int TLT_Load_Begin();
int TLT_Load_StartRelo();
int TLT_Load_WaitRelo();
int TLT_Load_StartDebug();
int TLT_Load_WaitDebug();
int TLT_Load_StartAnimation();
int TLT_Load_WaitAnimation();
int TLT_Load_StartMVD();
int TLT_Load_WaitMVD();
int TLT_Load_StartSound();
int TLT_Load_StartSoundBank();
int TLT_Load_WaitSoundBank();
int TLT_Load_SoundModules();
int TLT_Load_StartLevel();
int TLT_Load_WaitLevel();
int TLT_Load_StartPause();
int TLT_Load_WaitPause();
int TLT_Load_InitContent();
int TLT_Load_InitRepository();
int TLT_Load_End();

ToiletLoadState g_ToiletLoadStates[20] = {
    TLT_Load_Begin,
    TLT_Load_StartRelo,
    TLT_Load_WaitRelo,
    TLT_Load_StartDebug,
    TLT_Load_WaitDebug,
    TLT_Load_StartAnimation,
    TLT_Load_WaitAnimation,
    TLT_Load_StartMVD,
    TLT_Load_WaitMVD,
    TLT_Load_StartSound,
    TLT_Load_StartSoundBank,
    TLT_Load_WaitSoundBank,
    TLT_Load_SoundModules,
    TLT_Load_StartLevel,
    TLT_Load_WaitLevel,
    TLT_Load_StartPause,
    TLT_Load_WaitPause,
    TLT_Load_InitContent,
    TLT_Load_InitRepository,
    TLT_Load_End,
};

Toilet g_toilet;
