// The game's sound calls (sound.cpp): starting and pausing the sound system, loading a level's banks, the ambient track and
// the music, and the functions that the rest of the game plays sounds with. AI-assisted reconstruction from GR8E69; see
// docs/Sound.md and docs/research/sound-controls.md.
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "Sphere.h"
#include "GameObjects.h"
#include "CRC.h"
#include "SoundControls.h"
#include "SoundManager.h"
#include "Moh3SoundEvents.h"
#include "SceneObjects.h"
#include "Bullet.h"
#include "PlayerObject.h"
#include "ListenerDirection.h"
#include "ParameterFile.h"
#include "StringCRC.h"
#include "SND.h"
#include "SndSystem.h"
#include "EACore.h"
#include "PathTrack.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

extern "C" unsigned int OSGetSoundMode();
extern "C" void *DWI_alloc(const char *, int, int);
extern "C" int DWI_free(void *);
extern unsigned char SoundBankHeapStart[], SoundBankHeapSize[]; // from the linker script; the size is the symbol's address
extern int g_bInMultiplayerMode, g_bCoopMultiplayer;
extern float BOT_RUNSPEED;
void MakeNoise(ISceneNode *, int, float, int);
void TLT_ForceLoadFileNormalLocked(bool);
unsigned char *TLT_LoadFileNormal(const char *, int *, int);

bool MusicPaused = false;
static unsigned char *g_pUbr = 0, *g_pMpf = 0; // the level's sound table and music map
cSoundMan g_SoundMan __attribute__((aligned(32))); // 24 bytes stay free before it
static AmbientStreamSoundEvent gAmbientTrackEvent;
static int g_hAmbientTrack = -12;

static CColor _subtitle_rgb[3] = {
    CColor(255, 255, 255, 128),
    CColor(255, 255, 0, 128),
    CColor(0, 255, 0, 128),
};

// The bank with a mission's one-shot sounds: it loads in the background, and a second request waits for the first.
static int g_OneShotMemOffset = 0;
int g_OneShotLoadState = 0; // 0: none, 1: loading, 2: loaded
static int g_OneShotBankID = -1;
int g_OneShotBankHandle = -1;
static int g_OneShotBankPendingID = -1;

void *gMusicBuf = 0;
int gMusicBufSize = 0x14000;
void *gMusicMap = 0;
int gMusicHandle = -12;
int gMusicCurEvent = 0;
int gMusicProjectID = -1;
int unknown_802c4dcc = 1; // nothing uses it, and it has no symbol
int SoundHasBeenInitialized = 0;
static float g_sfxVolume = 1.0f;
static float g_musicVolume = 1.0f;
static int g_ambientSourceOnPlayer = 1;
static CVector3 g_ambientSourcePos __attribute__((aligned(16))) = CVector3(0.0f, 0.0f, 0.0f); // 8 bytes stay free before it
int g_bDisableSound = 0;

unsigned char gSndStreamBuf[0x28000];
static unsigned char g_OneShotStreamBuf[51200];
static unsigned char g_OneShotMem[471040];
static char g_OneShotBankPendingName[256];
SNDPLAYOPTS gMusicOpts;
static CSoldierObject *g_objSound; // the soldier whose face follows the sound that starts

static void music_Init(const char *, int);
static void music_Cleanup();
static void _userdata_client(SNDUSERDATACBINFO *);
// The music code's messages, without a body in this build.
static inline void msg(char *, ...) {}
static inline void err(char *, ...) {}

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
        SNDSYS_adduserdataclient(_userdata_client);
        SoundHasBeenInitialized = 1;
        Moh3SoundEvent::InitStaticData();
        SNDBANK_asyncpriority(110);
    }
    return 0;
}

int SoundClose() {
    if (g_bDisableSound) return -11;
    if (!SoundHasBeenInitialized) return -8;
    music_Cleanup();
    g_SoundMan.ShutdownStreams();
    SNDSYS_removeuserdataclient(_userdata_client);
    Snd::System::Restore();
    SoundHasBeenInitialized = 0;
    return 0;
}

void SoundQuickRestart() {
    MUSIC_Stop();
    g_hAmbientTrack = -12;
    if (g_bInMultiplayerMode) {
        MUSIC_Start(0, 500, 0);
        AmbientTrack_Select(GetStringCRC("DM_Amb"));
    }
    Moh3SoundEvent::InitStaticData();
    SoundSchedule &schedule = g_SoundMan.GetSchedule();
    SNDstopall();
    schedule.Shutdown();
    g_SoundMan.PurgeStreams();
    schedule.Init();
    g_SoundMan.ClearPause();
    if (MusicPaused) MUSIC_Pause(false);
}

void SoundDisable(bool disabled) { g_bDisableSound = disabled; }
int IsSoundDisabled() { return g_bDisableSound; }

void SOUND_PauseAll(bool pause) {
    SOUND_SfxPause(pause);
    SOUND_StreamPause(pause);
    MUSIC_Pause(pause);
}

void SOUND_SfxPause(bool pause) {
    g_SoundMan.PauseBankSounds(pause);
    Moh3SoundEvent::Pause(pause);
}

void SOUND_StreamPause(bool pause) {
    gAmbientTrackEvent.Pause(pause);
}

void InitLevelSoundModules(int level, int variant) {
    char music[256], bank[256];
    int size;
    int musicVariant = variant;
    if (level == 2) variant = 1;
    TLT_ForceLoadFileNormalLocked(true);
    sprintf(music, "data\\%d\\%d_%d\\sound\\%d_%dM.mpf", level, level, musicVariant, level, musicVariant);
    g_pMpf = TLT_LoadFileNormal(music, &size, 0);
    sprintf(bank, "data\\%d\\%d_%d\\sound\\%d_%d.ubr", level, level, variant, level, variant);
    g_pUbr = TLT_LoadFileNormal(bank, &size, 0);
    TLT_ForceLoadFileNormalLocked(false);
}

void LoadLevelSoundModules(int level, int variant) {
    if (g_bDisableSound) return;
    char music[256], stream[256];
    sprintf(music, "data\\%d\\%d_%d\\sound\\main.mus", level, level, variant);
    music_Init(music, 0);
    g_SoundMan.InitLevel(g_pUbr, 0, level, variant);
    sprintf(stream, "data\\%d\\%d_%d\\sound\\%d%dStr.ast", level, level, variant, level, variant);
    g_SoundMan.LoadLevelStreamFile(stream);
    g_OneShotBankID = -1;
    g_OneShotLoadState = 2;
    g_OneShotMemOffset = 0;
    Moh3SoundEvent::InitStaticData();
    g_hAmbientTrack = -12;
    MusicPaused = false;
}

void UnloadLevelSoundModules() {
    if (g_bDisableSound) return;
    g_SoundMan.RemoveLevelStreamFile();
    music_Cleanup();
}

int SoundLoadBank(unsigned char *data) {
    if (g_bDisableSound) return -11;
    return g_SoundMan.GetBankManager().AddSoundBank(data);
}

int SoundSetMasterVolume(int level) {
    if (g_bDisableSound) return 0;
    if (level < 0) level = 0;
    if (level > 127) level = 127;
    return SNDmastervol(level);
}

void SoundSetVolumes(float effects, float music) {
    if (g_bDisableSound) return;
    g_sfxVolume = effects;
    g_SoundMan.SetSfxVol(effects);
    g_musicVolume = music;
    g_SoundMan.SetMusicGain(music);
    MUSIC_SetVolume(music);
}

void SoundGetVolumes(float &sfx, float &music) {
    if (g_bDisableSound)
        return;
    sfx = g_sfxVolume;
    music = g_musicVolume;
}

void SoundGetOneShotBankID(int &id) { id = g_OneShotBankID; }
void SoundGetAmbientTrackEvent(int &track) { track = gAmbientTrackEvent.currentTrack; }
void SoundGetMusicEventID(int &id) { id = gMusicCurEvent; }

void SoundSync() {
    if (!g_bDisableSound) UpdateOneShotSoundStatus();
}

// Stand-in for a function that the original linker dropped: only its message is left. Frontline has the function, with this
// message in its loop; the rest here is simplified from it.
void ResetOneShotBank() {
    while (g_OneShotLoadState == 1) {
        DebugMsg("Waiting for one shot sound bank to finish loading...\n");
        UpdateOneShotSoundStatus();
    }
    UnLoadOneShotSound();
}

void UnLoadOneShotSound() {
    if (g_bDisableSound || g_OneShotBankHandle == -1 || g_OneShotLoadState != 2) return;
    g_SoundMan.GetBankManager().RemoveSoundBank(g_OneShotBankHandle);
    g_OneShotBankID = -1;
    g_OneShotBankHandle = -1;
    g_OneShotLoadState = 0;
    g_OneShotMemOffset = 0;
}

void UpdateOneShotSoundStatus() {
    if (g_bDisableSound || g_OneShotLoadState != 1) return;
    int status = g_SoundMan.GetBankManager().GetAsyncLoadStatus();
    if (status == 2 || status == 0) {
        g_OneShotLoadState = 2;
        if (g_OneShotBankPendingID != -1) {
            UnLoadOneShotSound();
            char *name = g_OneShotBankPendingName;
            void *buffer = g_OneShotStreamBuf;
            void *(*callback)(int) = OneShotMalloc;
            g_OneShotBankHandle = g_SoundMan.GetBankManager().LoadAsyncSoundBank(
                g_OneShotBankPendingID, name, buffer, sizeof(g_OneShotStreamBuf), callback);
            g_OneShotLoadState = 1;
            g_OneShotBankID = g_OneShotBankPendingID;
            g_OneShotBankPendingID = -1;
            g_OneShotMemOffset = 0;
        }
    }
}

void LoadOneShotSound(int id, int level, int variant) {
    if (g_bDisableSound || g_OneShotBankID == id) return;
    char name[64];
    sprintf(name, "data\\%d\\%d_%d\\sound\\%d%dL%d.abk", level, level, variant, level, variant, id);
    if (g_OneShotLoadState == 1) {
        strcpy(g_OneShotBankPendingName, name);
        g_OneShotBankPendingID = id;
    } else {
        UnLoadOneShotSound();
        void *buffer = g_OneShotStreamBuf;
        void *(*callback)(int) = OneShotMalloc;
        g_OneShotBankHandle = g_SoundMan.GetBankManager().LoadAsyncSoundBank(
            id, name, buffer, sizeof(g_OneShotStreamBuf), callback);
        g_OneShotLoadState = 1;
        g_OneShotBankID = id;
        g_OneShotMemOffset = 0;
    }
}

void LoadOneShotSoundMem(int id, char *data) {
    if (g_bDisableSound || g_OneShotBankID == id) return;
    g_OneShotMemOffset = 0;
    g_OneShotBankHandle = g_SoundMan.GetBankManager().LoadAsyncSoundBank(id, data, OneShotMalloc);
    g_OneShotBankID = id;
    g_OneShotMemOffset = 0;
    g_OneShotLoadState = 2;
}

void *OneShotMalloc(int bytes) {
    void *result = g_OneShotMem + g_OneShotMemOffset;
    g_OneShotMemOffset += bytes;
    return result;
}

static void AmbientTrack_Start() {
    if (g_bDisableSound)
        return;
    gAmbientTrackEvent.field_24 = 0;
    gAmbientTrackEvent.field_28 = 0.0f;
    gAmbientTrackEvent.field_3c = 70;
    gAmbientTrackEvent.field_3e = 70;
    g_hAmbientTrack = gAmbientTrackEvent.SendEvent();
    if (g_hAmbientTrack < 0) {
        err("AmbientTrack_Start():  SendEvent() FAILED!!! (error == %d)\n", g_hAmbientTrack);
        DebugMsg("\n!!! WARNING !!!\nAmbientTrack_Start():  SendEvent() FAILED!!! (error == %d)\n", g_hAmbientTrack);
        g_hAmbientTrack = -12;
    }
}

// Stand-in for a function that the original linker dropped: only its message is left. Frontline's file has the same
// function's message in the same place.
void AmbientTrack_Stop() {
    if (g_hAmbientTrack == -12)
        return;
    int result = gAmbientTrackEvent.EndEvent(g_hAmbientTrack);
    if (result < 0)
        err("AmbientTrack_Stop():  EndEvent() FAILED!!! (error == %d)\n", result);
    g_hAmbientTrack = -12;
}

void AmbientTrack_Select(int track) {
    if (g_bDisableSound)
        return;
    gAmbientTrackEvent.selectedTrack = track;
    if (g_hAmbientTrack == -12)
        AmbientTrack_Start();
    else if (track != gAmbientTrackEvent.currentTrack)
        g_hAmbientTrack = gAmbientTrackEvent.UpdateEvent(g_hAmbientTrack, 1);
}

void AmbientTrack_Volume(float volume) {
    if (g_bDisableSound)
        return;
    if (g_hAmbientTrack == -12)
        return;
    gAmbientTrackEvent.volume = volume;
}

void AmbientTrack_SetLocation(const CVector3 *location) {
    if (g_bDisableSound)
        return;
    if (g_hAmbientTrack == -12)
        return;
    g_ambientSourceOnPlayer = location == 0;
    if (g_ambientSourceOnPlayer)
        return;
    g_ambientSourcePos = *location;
}

static inline void SetAlias(SoundAliasEvent &event, const char *name) { event.alias = GetStringCRC(name); }

int PlayScriptedSoundFromCode(char *name) {
    if (g_bDisableSound)
        return -12;
    SoundAliasEvent event;
    SetAlias(event, name);
    return event.SendEvent();
}

unsigned short GetAzimuth(const CVector3 &position, const CPlayerObject *player) {
    if (g_bDisableSound)
        return 0;
    unsigned short azimuth = 0;
    GetAzimuthAndDistance(position, player, &azimuth, 0);
    return azimuth;
}

void GetAzimuthAndDistance(const CVector3 &position, const CPlayerObject *player,
                           unsigned short *azimuth, unsigned short *distance) {
    if (g_bDisableSound)
        return;
    const ISceneNode *listener = (const ISceneNode *)player;
    CVector3 origin;
    listener->GetPosition(origin);
    CVector3 delta;
    Difference(delta, position, origin);
    if (distance)
        *distance = (unsigned short)sqrtf(delta.LengthSquared());
    if (azimuth) {
        CMatrix world;
        listener->GetTMLocalToWorld(world);
        CMatrix inverse;
        inverse.FastInverse(world);
        CVector3 rotated;
        RotateDirection(rotated, delta, inverse);
        delta = rotated;
        delta.z = 0.0f;
        if (!(delta.LengthSquaredXY() <= 0.0001f)) {
            const float turnsPerRadian = 1.0f / 6.283185307179586f;
            *azimuth = (unsigned short)(int)(atan2f(delta.x, delta.y) * turnsPerRadian * 65536.0f);
        } else
            *azimuth = 0;
    }
}

float GetStaticObjSpeed(CStaticObject *object) {
    if (object->pathState > 1)
        return object->pathSpeed;
    return sqrtf(object->velocity.LengthSquared());
}

float GetStaticObjSpeedRelativeToPlayer(CStaticObject *object) {
    float speed = 0.0f;
    if (object) {
        CVector3 velocity = ((ISceneNode *)object)->GetWorldLinearVelocity();
        CVector3 playerVelocity;
        playerVelocity = ((ISceneNode *)g_scene.GetPlayer(0))->GetWorldLinearVelocity();
        CVector3 relative = velocity;
        relative -= playerVelocity;
        speed = sqrtf(relative.LengthSquared());
    } else {
        printf("Non static object calling GetSpeedRelativeToPlayer()! \n");
    }
    return speed;
}

static inline void SetCode(OpCodesSoundEvent &event, int value) { event.field_30 = value; }
static inline void SetField38(OpCodesSoundEvent &event, int value) { event.field_38 = value; }
static inline void SetSurface(OpCodesSoundEvent &event, int value) { event.field_2c = value; }

void PlayEnemyMovement(unsigned short code, int offset, CAnimObject *object) {
    OpCodesSoundEvent event;
    PositionSoundEmitter emitter;
    CVector3 position;
    ((ISceneNode *)object)->GetPosition(position);
    emitter.SetPosition(position);
    event.emitter = &emitter;
    // Noise for AI precedes the audio switch.
    if (g_bInMultiplayerMode && ((ISceneNode *)object)->AsAnimatedPlayerObject() && code == 0xca00) {
        ISceneNode *player = (ISceneNode *)((ISceneNode *)object)->AsAnimatedPlayerObject()->player;
        CVector3 velocity = player->GetWorldLinearVelocity();
        velocity.z = 0.0f;
        float squared = velocity.LengthSquaredXY();
        static float MAKENOISE_MIN_VEL = BOT_RUNSPEED * 0.8f;
        if (!(squared <= MAKENOISE_MIN_VEL * MAKENOISE_MIN_VEL))
            MakeNoise(player, 48, (squared + squared) / (BOT_RUNSPEED * BOT_RUNSPEED), 1);
    }
    if (g_bDisableSound)
        return;
    int opcode = code + offset - 0xca00;
    if (opcode > 99) {
        switch (opcode) {
        case 100:
            opcode = 23;
            break;
        case 101:
            opcode = 27;
            break;
        default:
            return;
        }
    }
    SetCode(event, opcode);
    SetSurface(event, object->groundSound);
    SetField38(event, 0);
    event.SendEvent();
}

void PlayAnimTriggeredSound(int alias, CAnimObject *object) {
    if (g_bDisableSound)
        return;
    ISceneNode *node = (ISceneNode *)object;
    if (node->GetScriptObject()) {
        SceneNodeSoundEmitter emitter;
        emitter.SetSceneNode(node);
        if (node->AsSoldierObject()) {
            ScriptDialogSoundAliasEvent event;
            event.emitter = &emitter;
            event.alias = alias;
            event.SendEvent();
        } else {
            SoundAliasEvent event;
            event.emitter = &emitter;
            event.alias = alias;
            event.SendEvent();
        }
    }
}

static inline void SetCode(ReloadSoundEvent &event, int value) { event.field_30 = value; }

void PlayReloadSound(int weapon, CAnimObject *object) {
    if (g_bDisableSound)
        return;
    ReloadSoundEvent event;
    PositionSoundEmitter emitter;
    if (((ISceneNode *)object)->GetScriptObject()) {
        CVector3 position;
        ((ISceneNode *)object)->GetPosition(position);
        emitter.SetPosition(position);
        event.emitter = &emitter;
    }
    SetCode(event, weapon);
    event.SendEvent();
}

static inline void SetSurface(ProjImpactSoundEvent &event, int value) { event.field_2c = value; }
static inline void SetType(ProjImpactSoundEvent &event, int value) { event.field_3c = value; }
static inline void SetAzimuth(ProjImpactSoundEvent &event, int value) { event.field_24 = value; }
static inline void SetDistance(ProjImpactSoundEvent &event, float value) { event.field_28 = value; }

void PlayImpactSound(unsigned short surface, unsigned short type, const CVector3 &position, bool local) {
    if (g_bDisableSound)
        return;
    ProjImpactSoundEvent event;
    SetType(event, type);
    SetSurface(event, surface);
    if (local) {
        SetAzimuth(event, 0);
        SetDistance(event, 0.0f);
    } else {
        CVector3 origin;
        CPlayerObject *player;
        if (g_bInMultiplayerMode || g_bCoopMultiplayer)
            player = g_scene.FindClosestPlayer(position);
        else
            player = g_scene.GetPlayer(0);
        ((ISceneNode *)player)->GetPosition(origin);
        unsigned short azimuth = GetAzimuth(position, player);
        CVector3 delta = position;
        delta -= origin;
        float distance = sqrtf(delta.LengthSquared());
        SetAzimuth(event, azimuth);
        SetDistance(event, distance + 0.5f);
    }
    event.SendEvent();
}

static inline float DotProduct(const CVector3 &a, const CVector3 &b) {
    float result = a.x * b.x;
    result += a.y * b.y;
    result += a.z * b.z;
    return result;
}

void PlayBackgroundImpactSound(CBullet *bullet, int surface) {
    if (g_bDisableSound)
        return;
    CVector3 velocity;
    bullet->GetVelocity(velocity);
    if (DotProduct(velocity, velocity) < 0.01f)
        return;
    CProjectileBullet *projectile = bullet->AsProjectile();
    CThrownBullet *thrown = bullet->AsThrown();
    if (thrown && ++thrown->impactCount > 3)
        return;
    CVector3 position;
    CVector3 origin;
    bullet->GetPosition(position);
    CPlayerObject *player;
    if (g_bInMultiplayerMode || g_bCoopMultiplayer)
        player = g_scene.FindClosestPlayer(position);
    else
        player = g_scene.GetPlayer(0);
    ((ISceneNode *)player)->GetPosition(origin);
    unsigned short azimuth = GetAzimuth(position, player);
    position -= origin;
    float distance = sqrtf(position.LengthSquared());
    ProjImpactSoundEvent event;
    event.field_2c = surface;
    if (projectile) {
        SetType(event, 1);
    } else {
        SetType(event, 2);
        if (thrown) {
            if (thrown->type == 4)
                SetType(event, 6);
            else
                SetType(event, 2);
        }
    }
    event.field_24 = azimuth;
    event.field_28 = distance;
    event.SendEvent();
}

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

int PlayBulletWhiz(const CVector3 &position, const CVector3 &velocity, CPlayerObject *player) {
    if (g_bDisableSound)
        return -12;
    unsigned short start = GetAzimuth(position, player);
    CVector3 delta;
    CVector3 origin;
    ((ISceneNode *)player)->GetPosition(origin);
    Difference(delta, origin, position);
    float distance = sqrtf(delta.LengthSquared());
    Normalize(delta);
    CVector3 direction = velocity;
    Normalize(direction);
    float dot = DotProduct(delta, direction);
    // Advance by twice the absolute projection onto the flight direction.
    float offset = __builtin_fabsf(distance * dot) * 2.0f;
    CVector3 step(direction.x * offset, direction.y * offset, direction.z * offset);
    CVector3 end;
    end.x = position.x + step.x;
    end.y = position.y + step.y;
    end.z = position.z + step.z;
    unsigned short finish = GetAzimuth(end, player);
    WhizBySoundEvent event;
    event.field_3c = start;
    event.field_40 = finish;
    event.field_28 = distance;
    return event.SendEvent();
}

// The pathx layer, which the music player (the PATH_ functions) plays through: a track is a stream or a sound bank. The
// names pathxinfo and PATHX_* are the original's; the struct, its members and the parameter names are inferred.
struct PATHXTRACK {
    int stream;                      // or the bank
    int handle;                      // of the bank's sound
    int request;
    int patch;
    int count;                       // the requests that fit
    int requestedVolume;             // the end of a fade, or -1
    unsigned short pitch;            // kept while it pauses
    unsigned char isSound;
    char name[9];
    char* bankData;
    SNDPLAYOPTS opts;
};

int (*pathabortmsg)(const char*, ...) = 0;
int (*pathprintf)(const char*, ...) = 0;
int unknown_802c4dec = 0; // nothing uses it, and it has no symbol
void (*pathService)() = 0;
void (*pathTimer)() = 0;
void (*pathCleanup)() = 0;
PATHXTRACK pathxinfo[24];

char* PATHX_iloadfile(char* filename);

// The pathx layer: PATHX_igetslot finds a free track slot, PATHX_iloadbank adds a track's sound
// bank from the given data or a loaded file, keeping only a copied header when the bank
// reports it needs just that (SNDbankadd returning 7), PATHX_iloadfile reads a whole file,
// and PATHX_isynctask runs the installed service.
int PATHX_igetslot() {
    int i;
    for (i = 0; i < 24; i++) {
        if (pathxinfo[i].stream < 0)
            break;
    }
    return i;
}

int PATHX_iloadbank(int track, char* filename, char* data) {
    int bank = -1;
    if (data)
        pathxinfo[track].bankData = data;
    else
        pathxinfo[track].bankData = PATHX_iloadfile(filename);
    if (!pathxinfo[track].bankData)
        return -39;
    if (SNDbankadd(&bank, pathxinfo[track].bankData) == 7) {
        int size = SNDbankheadersize(bank);
        char* header = (char*)MEM_allocz("PATHXbkh", size, 0);
        if (header) {
            SNDbankheadercopy(header, bank);
            MEM_free(pathxinfo[track].bankData);
            pathxinfo[track].bankData = header;
        }
    }
    return bank;
}

char* PATHX_iloadfile(char* filename) {
    int size = FILE_size(filename);
    if (!size)
        return 0;
    char* buffer = (char*)MEM_allocz("PATHXbnk", size, 0);
    int handle;
    FILESYS_opensync(filename, 1, 0, &handle);
    FILESYS_readsync(handle, 0, buffer, size, 0);
    FILESYS_closesync(handle, 0);
    return buffer;
}

int PATHX_isynctask(int, int) {
    if (pathService)
        pathService();
    return 0;
}

// The pathx layer: PATHX_milliseconds converts the timer tick to milliseconds,
// PATHX_overheadtrack sizes a track and PATHX_createtrack takes a slot, copies the play
// settings and name and creates a stream or loads a sound bank.
extern "C" int PATHX_milliseconds(void) {
    return 1000.0f * ((float)TIMER_gettick() / (float)TIMERhz);
}

extern "C" int PATHX_overheadtrack(int nodes, int streams) {
    int size = 0;
    if (streams > 0)
        size = SNDSTRM_overhead(nodes, streams) + 0x20000;
    return size;
}

extern "C" int PATHX_createtrack(char* filename, char* name, SNDPLAYOPTS* opts, int count, int streamSize,
                                 void* memory, int memorySize, char* bankData) {
    int track = PATHX_igetslot();
    if (track < 0)
        return -13;
    if (opts)
        pathxinfo[track].opts = *opts;
    else
        SNDplaysetdef(&pathxinfo[track].opts);
    sprintf(pathxinfo[track].name, "%s", name);
    if (streamSize > 0) {
        pathxinfo[track].stream = SNDSTRM_create(&pathxinfo[track].opts, count, streamSize, memory, memorySize);
    } else {
        pathxinfo[track].isSound = 1;
        pathxinfo[track].stream = PATHX_iloadbank(track, filename, bankData);
    }
    if (pathxinfo[track].stream < 0)
        return pathxinfo[track].stream;
    pathxinfo[track].count = count;
    return track;
}

// The pathx layer: track volume query and teardown, a stream track's readiness for another
// request, time remaining in milliseconds (sound time units are 10 ms), and installing and
// removing the service.
extern "C" int PATHX_getvolume(int track) {
    int volume;
    SNDSYS_entercritical();
    if (pathxinfo[track].isSound)
        volume = SNDCTRL_getprogvol(pathxinfo[track].handle);
    else
        volume = SNDSTRM_getprogvol(pathxinfo[track].stream);
    SNDSYS_leavecritical();
    return volume;
}

extern "C" void PATHX_destroytrack(int track) {
    PATHXTRACK* info = &pathxinfo[track];
    if (info->isSound) {
        SNDbankremove(info->stream);
        if (info->bankData)
            MEM_free(info->bankData);
    } else {
        SNDSTRM_destroy(info->stream);
    }
    info->stream = -1;
    info->handle = -1;
    info->request = -1;
    info->patch = -1;
    info->count = -1;
    info->requestedVolume = -1;
    info->isSound = 0;
    info->name[0] = 0;
    info->bankData = 0;
}

extern "C" int PATHX_readyfornewrequest(int track) {
    SNDSTREAMSTATUS status;
    SNDSTREAMREQUESTSTATUS request;
    int err;
    if (pathxinfo[track].isSound)
        return 1;
    SNDSYS_entercritical();
    err = SNDSTRM_status(pathxinfo[track].stream, &status);
    SNDSYS_leavecritical();
    if (err < 0)
        return 1;
    if (status.requests >= pathxinfo[track].count)
        return 0;
    SNDSYS_entercritical();
    err = SNDSTRM_requeststatus(status.request, &request);
    SNDSYS_leavecritical();
    if (err < 0)
        return 1;
    if (request.state == 3)
        return 1;
    if (request.state == 2 && (int)request.buffered >= (int)request.remaining)
        return 1;
    return 0;
}

extern "C" int PATHX_timeremaining(int track, int req) {
    SNDSTREAMREQUESTSTATUS request;
    int remaining = 0;
    if (pathxinfo[track].isSound) {
        SNDSYS_entercritical();
        remaining = SNDtimeremaining(pathxinfo[track].handle) * 10;
        SNDSYS_leavecritical();
    } else {
        SNDSYS_entercritical();
        int err = SNDSTRM_requeststatus(req, &request);
        SNDSYS_leavecritical();
        if (err >= 0)
            remaining = request.remaining;
        if (!remaining && err >= 0 && request.state != 3)
            return -1;
    }
    if (remaining < 0)
        remaining = 0;
    return remaining;
}

extern "C" void PATHX_initservice(void (*service)(), void (*timer)(), void (*cleanup)()) {
    int i;
    for (i = 0; i < 24; i++) {
        pathxinfo[i].stream = -1;
        pathxinfo[i].handle = -1;
        pathxinfo[i].request = -1;
        pathxinfo[i].patch = -1;
        pathxinfo[i].requestedVolume = -1;
        pathxinfo[i].isSound = 0;
        pathxinfo[i].name[0] = 0;
        pathxinfo[i].bankData = 0;
    }
    pathService = service;
    pathTimer = timer;
    pathCleanup = cleanup;
    SNDSYS_add100hzclient(timer);
    SYNCTASK_add(PATHX_isynctask, 5, 100);
    pathabortmsg = (int (*)(const char*, ...))REAL_abortmessage;
    pathprintf = printf;
}

extern "C" void PATHX_endservice(void) {
    if (pathService) {
        SNDSYS_remove100hzclient(pathTimer);
        SYNCTASK_del(PATHX_isynctask);
        pathService = 0;
        if (pathCleanup)
            pathCleanup();
        pathCleanup = 0;
        pathTimer = 0;
    }
}

// The pathx layer: queuing a file or playing a bank patch on a track, then hold, fade, volume,
// pause and stop, each forwarded to the track's sound or stream. PATHX_pause sets the pitch
// multiplier to zero and keeps the play settings' pitch in the track.
extern "C" int PATHX_status(int track, int *elapsed, int *remaining) {
    int err;
    SNDSTREAMSTATUS status;
    SNDSTREAMREQUESTSTATUS request;
    SNDSAMPLEATTR attributes;
    SNDSAMPLEDESC desc;
    SNDSAMPLEFORMAT format;
    *elapsed = -1;
    *remaining = -1;
    if (pathxinfo[track].stream < 0) return -8;
    if (pathxinfo[track].isSound) {
        if (pathxinfo[track].patch < 0) return -8;
        err = SNDBANK_patchinfo(pathxinfo[track].stream, pathxinfo[track].patch,
                                &format, &attributes, &desc);
        if (err < 0) return err;
        SNDSYS_entercritical();
        *remaining = SNDtimeremaining(pathxinfo[track].handle);
        SNDSYS_leavecritical();
        if (*remaining < 0) return *remaining;
        *remaining *= 10;
        *elapsed = (int)(((float)desc.frames / format.rate) * 1000.0f) - *remaining;
        return pathxinfo[track].handle;
    }

    SNDSYS_entercritical();
    err = SNDSTRM_status(pathxinfo[track].stream, &status);
    if (err >= 0) err = SNDSTRM_requeststatus(status.request, &request);
    SNDSYS_leavecritical();
    if (err < 0) return err;
    *elapsed = request.played;
    *remaining = request.remaining;
    return status.request;
}

extern "C" int PATHX_queuefile(int track, int user, char* name, int size, int volume, int start, int purge) {
    int result;
    if (volume >= 0) {
        pathxinfo[track].opts.volume = volume;
        PATHX_volume(track, volume);
    }
    if (pathxinfo[track].isSound) {
        if (start < 0)
            start = 0;
        pathxinfo[track].patch = size + start - 1;
        SNDSYS_entercritical();
        result = SNDBANK_play(pathxinfo[track].stream, pathxinfo[track].patch, &pathxinfo[track].opts);
        SNDSYS_leavecritical();
        pathxinfo[track].handle = result;
    } else {
        if (purge)
            SNDSTRM_purge(pathxinfo[track].stream);
        result = SNDSTRM_queuefile(pathxinfo[track].stream, user, name, size << 2);
        pathxinfo[track].request = result;
    }
    return result;
}

extern "C" void PATHX_modifyhold(int track, int hold) {
    if (!pathxinfo[track].isSound)
        SNDSTRM_modifyhold(pathxinfo[track].request, hold);
}

extern "C" int PATHX_fade(int track, int volume, int time) {
    int result;
    SNDSYS_entercritical();
    pathxinfo[track].requestedVolume = volume;
    if (pathxinfo[track].isSound)
        result = SNDautovol(pathxinfo[track].handle, time / 10, volume);
    else
        result = SNDSTRM_autovol(pathxinfo[track].stream, time, volume);
    SNDSYS_leavecritical();
    return result;
}

extern "C" int PATHX_volume(int track, int volume) {
    int current;
    int result = 0;
    SNDSYS_entercritical();
    if (pathxinfo[track].isSound)
        current = SNDCTRL_getprogvol(pathxinfo[track].handle);
    else
        current = SNDSTRM_getprogvol(pathxinfo[track].stream);
    if (pathxinfo[track].requestedVolume < 0 || pathxinfo[track].requestedVolume == current) {
        pathxinfo[track].requestedVolume = -1;
        if (current != volume && volume >= 0 && current >= 0) {
            if (pathxinfo[track].isSound)
                SNDvol(pathxinfo[track].handle, volume);
            else
                SNDSTRM_vol(pathxinfo[track].stream, volume);
        }
    } else {
        result = -8;
    }
    SNDSYS_leavecritical();
    return result;
}

extern "C" int PATHX_pause(int track, int pause) {
    int pitch;
    if (pause) {
        pathxinfo[track].pitch = pathxinfo[track].opts.pitchMult;
        pitch = 0;
    } else {
        pitch = pathxinfo[track].pitch;
    }
    SNDSYS_entercritical();
    if (pathxinfo[track].isSound)
        SNDpitchmult(pathxinfo[track].handle, pitch);
    else
        SNDSTRM_pitchmult(pathxinfo[track].stream, pitch);
    SNDSYS_leavecritical();
    return 0;
}

extern "C" int PATHX_stop(int track) {
    SNDSYS_entercritical();
    if (pathxinfo[track].isSound)
        SNDstop(pathxinfo[track].handle);
    else
        SNDSTRM_purge(pathxinfo[track].stream);
    SNDSYS_leavecritical();
    return 0;
}

static void music_Init(const char *file, int track) {
    if (g_bDisableSound) return;
    gMusicProjectID = PATH_addmapfile((PATHMAPVIEW *)g_pMpf);
    if (gMusicProjectID < 0) err("PATH_addmapfile failed %d", gMusicProjectID);

    int bytes = PATH_overheadtrack(2, 100) + gMusicBufSize;
    gMusicBuf = DWI_alloc("source/sound/sound.cpp:1899", bytes, 1024);
    if (!gMusicBuf) err("Can't alloc music streaming buffer of size %d", bytes);

    SNDplaysetdef(&gMusicOpts);
    gMusicOpts.azimuth = 0;
    gMusicOpts.volume = (int)(g_musicVolume * 127.0f);
    char name[256];
    strncpy(name, file, sizeof(name));
    unsigned int mask = 0x10000000u | (0x01000000u << gMusicProjectID);
    gMusicHandle = PATH_createtrack(mask, track, name, 750, &gMusicOpts, 2, 100, (char *)gMusicBuf, bytes);
    if (gMusicHandle < 0) err("Failed creating music track (%d)", gMusicHandle);
    else msg("track created 0x%x\n", gMusicHandle);
    MUSIC_Stop();
}

void MUSIC_Start(int level, int latency, int node) {
    if (g_bDisableSound || gMusicHandle < 0) return;
    MUSIC_SetLevel(level);
    MUSIC_SetLatency(latency);
    MUSIC_SetVolume(g_musicVolume);
    int result = PATH_jump(-1, node, 1);
    if (result < 0) err("PATH_jump Failed (%d)", result);
}

void MUSIC_Stop() {
    if (!g_bDisableSound && gMusicHandle >= 0) PATH_stop(gMusicHandle);
}

bool MUSIC_Pause(bool pause) {
    if (g_bDisableSound || gMusicHandle < 0) return false;
    PATH_pause(-1, pause ? 1 : 0);
    MusicPaused = pause;
    return pause;
}

static void music_Cleanup() {
    if (g_bDisableSound) return;
    MUSIC_Stop();
    PATHTRACKVIEW *track;
    while ((track = PATH_destroy(-1)) != 0) DWI_free(track);
    if (gMusicMap) TLT_CloseFile(gMusicMap);
    gMusicMap = 0;
    gMusicBuf = 0;
    gMusicHandle = -12;
}

int MUSIC_SetLevel(int level) {
    if (!g_bDisableSound) {
        if (level >= 0) {
            if (level > 127) level = 127;
        } else level = 0;
        PATH_control(gMusicHandle, level);
    }
    return 1;
}

int MUSIC_SetLatency(int latency) {
    if (!g_bDisableSound) {
        if (latency >= 50) {
            if (latency > 5000) latency = 5000;
        } else latency = 50;
        PATH_latency(gMusicHandle, latency);
    }
    return 1;
}

int MUSIC_SetVolume(float volume) {
    if (!g_bDisableSound)
        PATH_volume(gMusicHandle, (signed char)(int)(volume * g_musicVolume * 100.0f));
    return 1;
}

int MUSIC_SendEvent(int event) {
    if (!g_bDisableSound && event >= 0) {
        PATH_clearallevents(gMusicHandle);
        short code = ((unsigned short)gMusicProjectID << 8) | event;
        if (PATH_event(gMusicHandle, code, 1) >= 0) gMusicCurEvent = event;
    }
    return 1;
}

void MUSIC_Fade(float volume, int time) {
    if (!g_bDisableSound)
        PATH_fade(gMusicHandle, (int)(volume * g_musicVolume * 100.0f), time);
}

static void _userdata_client(SNDUSERDATACBINFO *info) {
    if (g_bDisableSound || !info->data || info->event != 1) return;
    unsigned char *start = info->data;
    unsigned char *chunk = start;
    if (*(unsigned int *)chunk == 0x5350494c) {
        g_objSound->SetFaceAnimationState(*(unsigned short *)(chunk + 4), info->handle);
        return;
    }
    while ((unsigned int)chunk - info->size < (unsigned int)start) {
        switch (*(unsigned int *)chunk) {
        // Zero takes the same exit as any other unknown tag.
        case 0: return;
        case 0x4e59534c:
            g_objSound->SetFaceAnimationState(*(unsigned short *)(chunk + 10), info->handle);
            break;
        case 0x54425553: break;
        default: return;
        }
        chunk += *(unsigned int *)(chunk + 4);
    }
}

