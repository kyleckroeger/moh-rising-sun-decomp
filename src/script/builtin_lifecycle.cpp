// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptSchedule.h"
#include "SoundManager.h"
#include "Objectives.h"
extern "C" void SNDstopall();

#include "Toilet.h"
extern int g_bCoopMultiplayer;
extern int g_numHints;
extern unsigned char g_pGenericSoundMemory[80];

#include "ScriptBuiltins.h"
#include "Endian.h"
#include "PlacementNew.h"
#include "MPWeaponSet.h"
#include "GameSettings.h"

void DebugMsg(const char *, ...);
void BSBifuncInvalid(int **, void *);
extern "C" void *DWI_alloc(const char *, int, int);
extern int g_levelWeaponSetID;
extern int g_bInMultiplayerMode;
extern int g_pNumBuiltInFunctions;

struct BuiltinData {
    int unknown; // The loader leaves the first word untouched.
    int version, checksum, count;
    BSBuiltinView *functions;
};
struct BuiltinDispatch {
    int crc;
    void (*function)(int **, void *);
};
extern BuiltinDispatch g_BIFCRCArray[583];

static inline bool IsMissionOneLevel16() {
    bool matches = false;
    if (g_GameSettings.profile->saveData.mission == 1)
        matches = g_GameSettings.profile->saveData.level == 16;
    return matches;
}

int BSInitBIFuncs() {
    LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)1, 0);
    BuiltinData *data = (BuiltinData *)TLT_LoadFileFromLevelBigFile((const char *)(*resource->data)->values[0], 0);
    ChangeEndian(data->version);
    ChangeEndian(data->checksum);
    ChangeEndian(data->count);
    ChangeEndian(data->functions);
    BSBuiltinView *functions = (BSBuiltinView *)((char *)data + (int)data->functions);
    for (int i = 0; i < data->count; ++i) {
        ChangeEndian(functions[i].crc);
        ChangeEndian(functions[i].field08);
        ChangeEndian(functions[i].stackAdjustment);
        ChangeEndian(functions[i].argumentCount);
    }
    if (data->version != 30) {
        DebugMsg("Version error on bif data file\n");
        DebugMsg("  engine version = %d.  file version = %d\n", 30, data->version);
        DebugMsg("  The script compiler and/or the engine needs to be updated\n");
    }
    if (data->checksum != 300704) {
        DebugMsg("Checksum error on bif data file\n");
        DebugMsg("  engine checksum = %d.  file checksum = %d\n", 300704, data->checksum);
        DebugMsg("  Scripts need to be rebuilt or the engine needs to be built with a new bsstruct.h\n");
    }
    // Re-read the offset after converting the records and reporting any diagnostics.
    data->functions = (BSBuiltinView *)((char *)data + (int)data->functions);
    g_pBuiltInFunctions = data->functions;
    g_pNumBuiltInFunctions = data->count;
    for (int i = 0; i < data->count; ++i)
        g_pBuiltInFunctions[i].function = BSBifuncInvalid;
    for (int i = 0; i < data->count; ++i) {
        for (int j = 0; j < 583; ++j) {
            if (g_BIFCRCArray[j].crc == g_pBuiltInFunctions[i].crc) {
                g_pBuiltInFunctions[i].function = g_BIFCRCArray[j].function;
                break;
            }
        }
    }
    g_SoundMan.GetSchedule().Init();
    g_SoundMan.paused = 0;
    g_DistanceToTargetSchedule.Init(DoDistanceToTarget, 5, 1);
    if (g_bCoopMultiplayer)
        g_TargetSearchSchedule.Init(DoTargetSearch, 3, 1);
    else
        g_TargetSearchSchedule.Init(DoTargetSearch, 5, 1);
    g_TargetCheckSchedule.Init(DoTargetCheck, 5, 7);
    g_CorpseSearchSchedule.Init(DoCorpseSearch, 5, 29);
    g_CheckObjectsInsideRangeSchedule.Init(DoCheckObjectsInsideRange, 5, 1);
    g_CheckObjectsOutsideRangeSchedule.Init(DoCheckObjectsOutsideRange, 5, 1);
    g_CheckObjectsInsideAngularRangeSchedule.Init(DoCheckObjectsInsideAngularRange, 5, 1);
    g_CheckObjectsOutsideAngularRangeSchedule.Init(DoCheckObjectsOutsideAngularRange, 5, 1);
    g_PositionSchedule.Init(DoPositionCheck, 5, 1);
    g_CheckObjectsInsideRangeSchedule_Secondary.Init(DoCheckObjectsInsideRange, 5, 1);
    g_CheckObjectsOutsideRangeSchedule_Secondary.Init(DoCheckObjectsOutsideRange, 5, 1);
    g_pPopUpMessageHandler = new (DWI_alloc("source/ai_script/bsbifunc.cpp:497", sizeof(PopUpMessageHandler), 1024))
        PopUpMessageHandler(g_systemFileData[1].name, g_systemFileData[0].name, g_systemFileData[2].name);
    g_pPopUpMessageHandler->LoadSubtitles(g_systemFileData[4].name,
        g_systemFileData[3].name, g_systemFileData[5].name);
    *(unsigned int *)(g_pGenericSoundMemory + 76) = 0xaeaeaeae;
    g_numHints = 0;
    if (g_bInMultiplayerMode && !IsMissionOneLevel16()) {
        if (g_levelWeaponSetID < 1 || g_levelWeaponSetID > 15) {
            DebugMsg("Invalid weapon set ID (%d)! Defaulting to 1... \n\n\n", g_levelWeaponSetID);
            g_levelWeaponSetID = 1;
        }
        g_pMPWeaponSet = (MPWeaponSetResource *)TLT_FindNextResourceByTypeAndVal(
            (TLTResourceID)13, 0, g_levelWeaponSetID, 0);
    } else {
        g_pMPWeaponSet = 0;
    }
    return 0;
}

int BSResetBIFuncs() {
    LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)1, 0);
    TLT_LoadFileFromLevelBigFile((const char *)(*resource->data)->values[0], 0);
    g_SoundMan.GetSchedule().Init();
    g_SoundMan.paused = 0;
    g_DistanceToTargetSchedule.Reset(DoDistanceToTarget, 5, 1);
    if (g_bCoopMultiplayer)
        g_TargetSearchSchedule.Reset(DoTargetSearch, 3, 1);
    else
        g_TargetSearchSchedule.Reset(DoTargetSearch, 5, 1);
    g_TargetCheckSchedule.Reset(DoTargetCheck, 5, 7);
    g_CorpseSearchSchedule.Reset(DoCorpseSearch, 5, 29);
    g_CheckObjectsInsideRangeSchedule.Reset(DoCheckObjectsInsideRange, 5, 1);
    g_CheckObjectsOutsideRangeSchedule.Reset(DoCheckObjectsOutsideRange, 5, 1);
    g_CheckObjectsInsideAngularRangeSchedule.Reset(DoCheckObjectsInsideAngularRange, 5, 1);
    g_CheckObjectsOutsideAngularRangeSchedule.Reset(DoCheckObjectsOutsideAngularRange, 5, 1);
    g_PositionSchedule.Reset(DoPositionCheck, 5, 1);
    g_CheckObjectsInsideRangeSchedule_Secondary.Reset(DoCheckObjectsInsideRange, 5, 1);
    g_CheckObjectsOutsideRangeSchedule_Secondary.Reset(DoCheckObjectsOutsideRange, 5, 1);
    if (g_pPopUpMessageHandler) {
        delete g_pPopUpMessageHandler;
        g_pPopUpMessageHandler = 0;
    }
    g_pPopUpMessageHandler = new PopUpMessageHandler(g_systemFileData[1].name,
        g_systemFileData[0].name, g_systemFileData[2].name);
    g_pPopUpMessageHandler->LoadSubtitles(g_systemFileData[4].name,
        g_systemFileData[3].name, g_systemFileData[5].name);
    *(unsigned int *)(g_pGenericSoundMemory + 76) = 0xaeaeaeae;
    g_numHints = 0;
    return 0;
}

int BSCleanUpBIFuncs() {
    g_DistanceToTargetSchedule.Shutdown();
    g_TargetSearchSchedule.Shutdown();
    g_TargetCheckSchedule.Shutdown();
    cSoundMan &sound = g_SoundMan;
    SNDstopall();
    sound.GetSchedule().Shutdown();
    sound.PurgeStreams();
    g_CorpseSearchSchedule.Shutdown();
    g_CheckObjectsInsideRangeSchedule.Shutdown();
    g_CheckObjectsOutsideRangeSchedule.Shutdown();
    g_CheckObjectsInsideAngularRangeSchedule.Shutdown();
    g_CheckObjectsOutsideAngularRangeSchedule.Shutdown();
    g_PositionSchedule.Shutdown();
    g_CheckObjectsInsideRangeSchedule_Secondary.Shutdown();
    g_CheckObjectsOutsideRangeSchedule_Secondary.Shutdown();
    if (g_pPopUpMessageHandler)
        delete g_pPopUpMessageHandler;
    return 0;
}

int BSUpdateBIFuncs() {
    g_DistanceToTargetSchedule.Update();
    g_TargetSearchSchedule.Update();
    g_TargetCheckSchedule.Update();
    g_CorpseSearchSchedule.Update();
    g_CheckObjectsInsideRangeSchedule.Update();
    g_CheckObjectsOutsideRangeSchedule.Update();
    g_CheckObjectsInsideAngularRangeSchedule.Update();
    g_CheckObjectsOutsideAngularRangeSchedule.Update();
    g_PositionSchedule.Update();
    g_CheckObjectsInsideRangeSchedule_Secondary.Update();
    g_CheckObjectsOutsideRangeSchedule_Secondary.Update();
    return 0;
}

void BSBifuncInvalid(int **stack, void *) {
    DebugMsg("WARNING: Your engine has no implementation for BIF CRC 0x%x\n...ignoring\n",
             g_pBuiltInFunctions[g_iCurrentBIFIndex].crc);
    DebugMsg("  look in source\\ai_script\\bsbifunc.h for string name of BIF CRC\n");
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
