// AI-assisted event interfaces and table order from GR8E69. See docs/research/audio-scheduling.md.
#ifndef GAME_MOH3_SOUND_EVENTS_H
#define GAME_MOH3_SOUND_EVENTS_H
#pragma interface
#include "SoundEvents.h"
#include "SoundManager.h"
#include "GameSoundEmitter.h"

class Moh3SoundEvent : public SoundEvent {
  public:
    int field_24;
    float field_28;
    int field_2c, field_30;
    float volume;
    int field_38;

    static int s_paused;
    static void InitStaticData();
    static void Pause(bool);
    Moh3SoundEvent();
    Moh3SoundEvent(const Moh3SoundEvent &);
    virtual ~Moh3SoundEvent() {}
    virtual int UpdateEvent(unsigned int) { return 0; }
    virtual int EndEvent(unsigned int);
};

class ScriptSoundAliasEvent : public SoundAliasEvent {
  public:
    static void InitStaticData();
    static dwi::list<SoundEntry *> s_entries;
    static void NotifyScriptCallback(SoundEntry *, SoundCBEventCode);
    static void DoScriptCallback(unsigned int);
    ScriptSoundAliasEvent();
    virtual ~ScriptSoundAliasEvent() {}
    virtual int SendEvent();
    virtual int EndEvent(unsigned int);
};

class ScriptDialogSoundAliasEvent : public ScriptSoundAliasEvent {
  public:
    static void InitStaticData();
    static dwi::list<SoundEntry *> s_entries;
    static void NotifyScriptCallback(SoundEntry *, SoundCBEventCode);
    ScriptDialogSoundAliasEvent();
    virtual ~ScriptDialogSoundAliasEvent() {}
    virtual int SendEvent();
};

// Only the slots needed for the original tables are established for these events.
class GunshotSoundEvent : public Moh3SoundEvent {
  public:
    static int RemoveEvent(unsigned int);
    static void NotifyCallback(SoundEntry *, SoundCBEventCode);
    static void InitStaticData();
    static dwi::list<unsigned int> s_npcActiveGunshots;
    static dwi::list<unsigned int> s_playerActiveGunshots;
    virtual ~GunshotSoundEvent() {}
    virtual int SendEvent();
    virtual int EndEvent(unsigned int);
};
class ProjImpactSoundEvent : public Moh3SoundEvent {
  public:
    static void InitStaticData();
    static dwi::list<unsigned int> s_activeProjImpacts;
    virtual ~ProjImpactSoundEvent() {}
    virtual int SendEvent();
};
class OpCodesSoundEvent : public Moh3SoundEvent {
  public:
    virtual ~OpCodesSoundEvent() {}
    virtual int SendEvent();
};
class WhizBySoundEvent : public Moh3SoundEvent {
  public:
    int field_3c, field_40, field_44;
    float field_48;
    int field_4c;
    float field_50;
    WhizBySoundEvent(const WhizBySoundEvent &);
    WhizBySoundEvent &operator=(const WhizBySoundEvent &);
    virtual ~WhizBySoundEvent() {}
    virtual int SendEvent();
};
struct AEMS_RELOADEVENT1;
class ReloadSoundEvent : public Moh3SoundEvent {
  public:
    ReloadSoundEvent(const AEMS_RELOADEVENT1 *);
    virtual ~ReloadSoundEvent() {}
    virtual int SendEvent();
};

class AiVocalsSoundEvent : public Moh3SoundEvent {
  public:
    int field_3c, field_40;
    virtual ~AiVocalsSoundEvent() {}
    virtual int SendEvent();
    virtual int EndEvent(unsigned int);
    int GetSoundEntries(bool &);
    static void NotifyCallback(SoundEntry *, SoundCBEventCode);
};

class AmbientStreamSoundEvent : public Moh3SoundEvent {
  public:
    static void InitStaticData();
    static dwi::list<SoundEntry *> s_entries;
    static dwi::list<unsigned int> s_ActiveAmbiences;
    short field_3c, field_3e;
    unsigned char unknown_40[0x44 - 0x40];
    int selectedTrack, currentTrack;
    virtual ~AmbientStreamSoundEvent() {}
    virtual int EndEvent(unsigned int) { return 1; }
    void Pause(bool);
    virtual int SendEvent();
    int UpdateEvent(unsigned int, int);
};

struct AEMS_VEHICLEMOVEMENTEVENT;
struct VehiclePitchRange {
    int percent, speed;
};
class VehicleMvmtSoundEvent : public Moh3SoundEvent {
  public:
    static void InitStaticData();
    int state, vehicle, mode, oneShot, field_4c;
    int basePitch;
    float speed;
    unsigned int id, handle;
    float field_60;
    int field_64;
    SceneNodeSoundEmitter source;
    static int s_iNumPitchAdjust;
    static VehiclePitchRange s_pitchAdjustTable[];
    static dwi::list<SoundEntry *> s_entries;

    VehicleMvmtSoundEvent(const AEMS_VEHICLEMOVEMENTEVENT *);
    VehicleMvmtSoundEvent(const VehicleMvmtSoundEvent &);
    VehicleMvmtSoundEvent &operator=(const VehicleMvmtSoundEvent &);
    virtual ~VehicleMvmtSoundEvent() {}
    virtual int SendEvent();
    virtual int UpdateEvent(unsigned int);
    virtual int EndEvent(unsigned int);
    virtual void SetEmitter(SoundEmitter *);
    int CheckValidInputs();
    unsigned int AddSoundsToScheduler(SoundEntryPool &) const;
    void GetSoundEntries(SoundEntryPool &) const;
    int ComputePitch(float);
    float GetObjSpeed() const;
    void UpdateVehicleSound(int);
    void PlayOneshotSound();
    static void NotifyCallback(SoundEntry *, SoundCBEventCode);
};

class ChangeWeaponSoundEvent : public Moh3SoundEvent {
  public:
    virtual ~ChangeWeaponSoundEvent() {}
    virtual int SendEvent();
};

class VehicleMvmtSoundMan {
  public:
    typedef dwi::list<VehicleMvmtSoundEvent>::iterator Iterator;
    dwi::list<VehicleMvmtSoundEvent> sounds;
    unsigned int nextID;
    Iterator FindVehicleMvmtSound(unsigned int);
    Iterator FindVehicleMvmtSoundBySoundHandle(unsigned int);
    void AddVehicleMvmtSound(VehicleMvmtSoundEvent &);
};

typedef char AmbientEventSize[sizeof(AmbientStreamSoundEvent) == 76 ? 1 : -1];
typedef char VehicleEventSize[sizeof(VehicleMvmtSoundEvent) == 132 ? 1 : -1];
typedef char VehicleManagerSize[sizeof(VehicleMvmtSoundMan) == 164 ? 1 : -1];
#endif
