// The game's sound events (Moh3SoundEvent.cpp): the scripts' aliases, the voices, and the shots, impacts, movements and
// vehicles whose alias is put together from names. AI-assisted reconstruction from GR8E69; see docs/Sound.md and
// docs/research/audio-scheduling.md.
#include "profile.h"
#include "DwiContainers.h"
#include <map>
#include "CRC.h"
#include "GameObjects.h"
#include "Moh3SoundEvents.h"
#include "SoundEventLists.h"
#include "SoundEntryPool.h"
#include "NPCVocal.h"
#include "SoundControls.h"
#include "SND.h"
#include "Color.h"
#include "StringCRC.h"
#include "MathFun.h"
#include <stdio.h>
#include <string.h>

extern int g_bInMultiplayerMode;
int BSObjectTriggerEvent(BSObject *, unsigned short, void *, BSObject *, bool);
int GetSubtitleIndexFromCRC(unsigned int);
void DisplaySubtitle(int, CColor);
void DebugMsg(const char *, ...);

// The names that make up the aliases.
static char *s_pszProjectile[] = {
    "Bullet", "Grenade", "Sword", "Helmet", "Melee", "Knife", "Bayonet", "Shovel",
};
static int s_iNumProjectile = sizeof(s_pszProjectile) / sizeof(s_pszProjectile[0]);
static char *s_pszSurface[] = {
    "MetalLight", "MetalMedium", "MetalHeavy", "WoodHollow", "WoodSolid", "Brick", "Concrete", "Ceramic", "DirtWet",
    "DirtDry", "SandWet", "SandDry", "Mud", "GlassSpiderweb", "GlassBulletproof", "GlassShatter",
    "GlassShatterLarge", "GlassShatterPanes", "GlassBullethole", "Pillow", "Cloth", "Rug", "WaterShallow",
    "WaterDeep", "Spray", "Vapor", "Stream", "Foliage", "GrassTallMatted", "GrassShortMatted", "GrassShort",
    "GrassTall", "GrassDryMatted", "GrassDry", "Rice", "Bulb", "Rubber", "Gravel", "StoneSoft", "StoneHard",
    "Flesh",
};
static int s_iNumSurface = sizeof(s_pszSurface) / sizeof(s_pszSurface[0]);
static char *s_pszVehicle[] = {
    "Tank", "Jeep", "Truck", "Motorcycle", "Tank", "StaffCar", "Plane", "Boat", "Tankette",
};
static int s_iNumVehicle = sizeof(s_pszVehicle) / sizeof(s_pszVehicle[0]);
static char *s_pszVehicleStates[] = {
    "Start", "Stop", "Move_LP", "Move_Accel_LP", "Idle_LP", "Skid", "Destroy",
};
static int s_iNumVehicleState = sizeof(s_pszVehicleStates) / sizeof(s_pszVehicleStates[0]);
static char *s_pszVehicleDoppler[] = {
    "Slow_By", "Med_By", "Fast_By", "Swift_By",
};
static char *s_pszAIState[] = {
    "Hit", "Death", "ID2CUR", "CU2ALT", "AL2ATK", "AT2ALT", "AL2CUR", "CU2IDL", "TKCOVR", "GRNADE", "Alarm", "Fall",
    "Success", "CHRATK", "Bonzai",
};
static int s_iNumAIState = sizeof(s_pszAIState) / sizeof(s_pszAIState[0]);
static char *s_pszOpcode[] = {
    "Scuff_Short", "Scuff_Long", "Skid", "Tap", "Step_Slow", "Step_SlowWalk", "Step_Walk", "Step_SlowRun",
    "Step_Run", "Step_Hard", "Bump_A", "Bump_B", "Bump_C", "Thud_A", "Thud_B", "Thud_C", "Kathump_A", "Kathump_B",
    "Kathump_C", "Rustle_Medium", "Rustle_Dramatic",
};
static int s_iNumOpcode = sizeof(s_pszOpcode) / sizeof(s_pszOpcode[0]);
static char *s_pszVoiceType[] = {
    "Enemy", "Friendly", "Chindit1", "Chindit2", "Donny", "Harrison", "Gunny", "Tanaka", "Clemens", "Floyd",
    "Bromley", "JapNCO", "JapOfficer", "JapWorker", "Kempeitai", "Bodyguard",
};
static int s_iNumVoiceType = sizeof(s_pszVoiceType) / sizeof(s_pszVoiceType[0]);
static char *s_pszGunType[] = {
    "NPC_Model_14", "Colt_45", "NPC_Colt_45", "Welrod", "NPC_Welrod", "NPC_Luger", "NPC_Arisaka_38", "Springfield",
    "NPC_Springfield", "M1_Garand", "NPC_M1_Garand", "NPC_Lee_Enfield", "Shotgun", "NPC_Shotgun", "Thompson",
    "NPC_Thompson", "NPC_Sten", "Sten_Silenced", "NPC_Sten_Silenced", "Model_11", "NPC_Model_11", "Model_99",
    "NPC_Model_99", "BAR", "NPC_BAR", "Model_99_Gren", "NPC_Model_99_Gren", "Mk2_Frag_Gren", "NPC_Mk2_Frag_Gren",
    "NPC_Mortar", "PTBoat_MG", "WC_MMG", "Model_11_MG", "Lewis_MG", "Howitzer", "AA_Gun", "Bazooka", "Mortar",
    "NPC_Model_11_MG", "NPC_PTBoat_MG", "NPC_WC_MMG", "NPC_Lewis_MG", "NPC_Howitzer", "NPC_AA_Gun", "NPC_Bazooka",
    "Jap_plane_MG", "Knife", "Shovel", "TankTurret",
};
static int s_iNumGunType = sizeof(s_pszGunType) / sizeof(s_pszGunType[0]);
static char *s_pszWeaponReload[] = {
    "m1_ejectclip", "m1_reload", "g98_boltaction", "shot_pumpback", "shot_loadshell", "shot_pumpfwd",
    "shot_pumpaction", "mp40_ejectmag", "mp40_insertmag", "mp40_pullslider", "thom_ejectmag", "thom_insertmag",
    "thom_pullslider", "spring_boltaction1", "spring_boltaction2", "spring_boltaction3", "spring_boltaction4",
    "spring_insertround", "bar_ejectmag", "bar_insertmag", "bar_pullslider", "g43_ejectmag", "g43_insertmag",
    "g43_pullslider", "panzer_reload", "stg44_ejectmag", "stg44_insertmag", "stg44_pullslider", "p38_ejectmag",
    "p38_insertmag", "p38_pullslid", "sil_ejectmag", "sil_insertmag", "sil_pullslider", "colt_ejectmag",
    "colt_insertmag", "colt_pullslider", "p38_npcejectmag", "p38_npcinsertmag", "p38_npcslapmag",
    "mp40_npcejectmag", "mp40_npcinsertmag", "mp40_npcpullslider", "panzer_npcreload", "m1_npcreload",
};
static int s_iNumWeaponReload = sizeof(s_pszWeaponReload) / sizeof(s_pszWeaponReload[0]);

int Moh3SoundEvent::s_paused = 0;
VehiclePitchRange VehicleMvmtSoundEvent::s_pitchAdjustTable[] = { // one for each s_pszVehicle
    {40, 30}, {40, 30}, {40, 8}, {40, 40}, {40, 3}, {40, 30}, {40, 40}, {40, 15}, {40, 20},
};
int VehicleMvmtSoundEvent::s_iNumPitchAdjust = sizeof(s_pitchAdjustTable) / sizeof(s_pitchAdjustTable[0]);

inline VehicleMvmtSoundMan::VehicleMvmtSoundMan() : nextID(1) { sounds.reserve(64); }

NPCVocalMan g_npcVocalMan;
static VehicleMvmtSoundMan s_vehSoundMan;
static SoundEntryPool s_soundEntries;
static SoundEntryPool s_soundEntries2; // nothing uses it
dwi::list<SoundEntry *> ScriptSoundAliasEvent::s_entries;
dwi::list<SoundEntry *> ScriptDialogSoundAliasEvent::s_entries;
dwi::list<unsigned int> GunshotSoundEvent::s_npcActiveGunshots;
dwi::list<unsigned int> GunshotSoundEvent::s_playerActiveGunshots;
dwi::list<unsigned int> ProjImpactSoundEvent::s_activeProjImpacts;
static dwi::list<WhizBySoundEvent> s_activeWhizBys;
AiVocalsSoundEvent::VocalEntry AiVocalsSoundEvent::s_dataTable[32]; // nothing uses it
dwi::list<SoundEntry *> AmbientStreamSoundEvent::s_entries;
dwi::list<SoundEntry *> AmbientStreamSoundEvent::s_oldSoundEntries; // nothing uses it
dwi::list<unsigned int> AmbientStreamSoundEvent::s_ActiveAmbiences;
dwi::list<SoundEntry *> VehicleMvmtSoundEvent::s_entries;
static char s_szAliasStr[256];

static inline void LookupAlias() {
    g_SoundMan.GetSoundEntries(s_soundEntries, GetStringCRC(s_szAliasStr));
}

static inline void ResetVoices(NPCVocalMan &manager) {
    manager.playing.clear();
    manager.recent.clear();
}

static inline void ResetVehicles(VehicleMvmtSoundMan &manager) {
    manager.sounds.clear();
    manager.nextID = 1;
}

void Moh3SoundEvent::InitStaticData() {
    s_soundEntries.Clear();
    ResetVoices(g_npcVocalMan);
    ResetVehicles(s_vehSoundMan);
    ScriptSoundAliasEvent::InitStaticData();
    ScriptDialogSoundAliasEvent::InitStaticData();
    GunshotSoundEvent::InitStaticData();
    ProjImpactSoundEvent::InitStaticData();
    WhizBySoundEvent::InitStaticData();
    VehicleMvmtSoundEvent::InitStaticData();
    AmbientStreamSoundEvent::InitStaticData();
    s_paused = 0;
    g_npcVocalMan.paused = 0;
}

void Moh3SoundEvent::Pause(bool paused) {
    s_paused = paused;
    g_npcVocalMan.paused = paused;
}

int Moh3SoundEvent::EndEvent(unsigned int id) {
    g_SoundMan.GetSchedule().RemoveSound(id);
    return 0;
}

ScriptSoundAliasEvent::ScriptSoundAliasEvent() {
    field_08 = (int)NotifyScriptCallback;
    field_1c = 3;
}

void ScriptSoundAliasEvent::InitStaticData() {
    s_entries.clear();
    s_entries.reserve(16);
}

int ScriptSoundAliasEvent::SendEvent() {
    field_10[2] = -1;
    return SoundAliasEvent::SendEvent();
}

void ScriptSoundAliasEvent::DoScriptCallback(unsigned int id) {
    s_entries.clear();
    dwi::list<SoundEntry *> &active = s_entries;
    g_SoundMan.GetSchedule().GetSoundEntries(id, active);
    if (active.begin() != active.end()) {
        const int *params = (*active.begin())->params;
        if (params[0]) {
            int event = params[1];
            if (event != -1) BSObjectTriggerEvent((BSObject *)params[0], event, 0, 0, false);
        }
    }
}

int ScriptSoundAliasEvent::EndEvent(unsigned int id) {
    g_npcVocalMan.RemoveVocal(id, 1);
    return 0;
}

void ScriptSoundAliasEvent::NotifyScriptCallback(SoundEntry *entry, SoundCBEventCode code) {
    if (code & 2) {
        int *args = entry->params;
        BSObject *object = (BSObject *)args[0];
        if (object) {
            int event = args[1];
            if (event != -1) BSObjectTriggerEvent(object, event, 0, 0, false);
        }
    }
    if (code & 1) {
        int subtitle = entry->params[2];
        CColor white(255, 255, 255, 255);
        if (subtitle < 0) subtitle = GetSubtitleIndexFromCRC(entry->subtitleCRC);
        if (subtitle >= 0 && !g_bInMultiplayerMode) DisplaySubtitle(subtitle, white);
    }
}

NPCVocalData::NPCVocalData(const NPCVocalData &other) {
    *this = other;
}

NPCVocalData &NPCVocalData::operator=(const NPCVocalData &other) {
    object = other.object;
    handle = other.handle;
    gate = other.gate;
    type = other.type;
    counting = other.counting;
    return *this;
}

void NPCVocalData::DecrementObjGate(float elapsed) {
    gate -= elapsed;
}

void ResolveBankMask(int &mask) {
    if (!(mask & 0x40000000)) {
        int bank = 1;
        while (bank < 30 && !g_SoundMan.GetBankManager().GetAsyncIsLoaded((EUberBankTypes)bank))
            ++bank;
        mask &= 1 << (bank - 1);
    } else mask &= 0x40000000;
}

NPCVocalMan::NPCVocalMan() : paused(0) {
    recent.reserve(75);
    playing.reserve(32);
}

int NPCVocalMan::GetVocalTypePlaying(const void *object) const {
    int type = 0;
    if (!object) return 0;
    for (Iterator it = playing.begin(); it != playing.end(); it++) {
        if (object == (*it).object.Get()) type = (*it).type;
    }
    return type;
}

int NPCVocalMan::HasVocalPlayedRecently(int patch, int mask) {
    RecentIterator it(0);
    ResolveBankMask(mask);
    for (it = recent.begin(); it != recent.end(); it++) {
        if ((*it).patch == patch && (*it).bankMask == mask) return 1;
    }
    return 0;
}

void NPCVocalMan::AddOrReplaceVocal(const NPCVocalData &voice, RecentSoundRecord *record) {
    for (Iterator it = playing.begin(); it != playing.end(); it++) {
        if (voice.object.Get() == (*it).object.Get()) {
            if ((*it).type == 3) ScriptSoundAliasEvent::DoScriptCallback((*it).handle);
            g_SoundMan.GetSchedule().RemoveSound((*it).handle);
            playing.erase(it);
            break;
        }
    }
    if (record) {
        int mask = record->bankMask;
        ResolveBankMask(mask);
        record->bankMask = mask;
        recent.push_back(*record);
    }
    playing.push_back(voice);
}

void NPCVocalMan::RemoveVocal(unsigned int handle, int stop) {
    for (Iterator it = playing.begin(); it != playing.end(); it++) {
        if ((*it).handle == handle) {
            if (stop == 1) g_SoundMan.GetSchedule().RemoveSound(handle);
            playing.erase(it);
            break;
        }
    }
}

void NPCVocalMan::RemoveVocal(void *object, int stop) {
    if (!object) return;
    for (Iterator it = playing.begin(); it != playing.end(); it++) {
        if ((*it).object.Get() == object) {
            if (stop == 1) g_SoundMan.GetSchedule().RemoveSound((*it).handle);
            playing.erase(it);
            break;
        }
    }
}

void NPCVocalMan::Update(float elapsed) {
    if (paused) return;
    RecentIterator record = recent.begin();
    while (record != recent.end()) {
        (*record).remaining -= elapsed;
        if (!((*record).remaining > 0.0f)) record = recent.erase(record);
        else record++;
    }

    Iterator it = playing.begin();
    while (it != playing.end()) {
        if ((*it).counting) {
            (*it).DecrementObjGate(elapsed);
            if ((*it).gate <= 0.0f || !(*it).object.Get())
                it = playing.erase(it);
            else
                it++;
        } else {
            it++;
        }
    }
}

void NPCVocalMan::StartGateCountdown(unsigned int handle) {
    for (Iterator it = playing.begin(); it != playing.end(); it++) {
        if ((*it).handle == handle) (*it).counting = 1;
    }
}

ScriptDialogSoundAliasEvent::ScriptDialogSoundAliasEvent() {
    field_08 = (int)NotifyScriptCallback;
    field_1c = 3;
}

void ScriptDialogSoundAliasEvent::InitStaticData() {
    s_entries.clear();
    s_entries.reserve(16);
}

// Inferred: the object writes both members through one copy of the record's address.
static inline void SetGate(NPCVocalData &voice, float gate) { voice.gate = gate; }
static inline void SetType(NPCVocalData &voice, int type) { voice.type = type; }

int ScriptDialogSoundAliasEvent::SendEvent() {
    int subtitle = GetSubtitleIndexFromCRC(alias);
    field_10[2] = subtitle;
    int id = SoundAliasEvent::SendEvent();
    if (id && emitter->GetObjRef() && subtitle > -1) {
        s_entries.clear();
        dwi::list<SoundEntry *> &active = s_entries;
        g_SoundMan.GetSchedule().GetSoundEntries(id, active);
        for (dwi::list<SoundEntry *>::iterator it = active.begin(); it != active.end(); it++)
            (*it)->filterEnabled = 1;
        NPCVocalData voice;
        voice.object = (ISceneNode *)emitter->GetObjRef();
        voice.handle = id;
        SetGate(voice, 0.0f);
        SetType(voice, 3);
        g_npcVocalMan.AddOrReplaceVocal(voice, 0);
    }
    return id;
}

void ScriptDialogSoundAliasEvent::NotifyScriptCallback(SoundEntry *entry, SoundCBEventCode code) {
    if (code & 2) g_npcVocalMan.RemoveVocal(entry->eventID, 0);
    ScriptSoundAliasEvent::NotifyScriptCallback(entry, code);
}

void GunshotSoundEvent::InitStaticData() {
    s_npcActiveGunshots.clear();
    s_playerActiveGunshots.clear();
    s_npcActiveGunshots.reserve(6);
    s_playerActiveGunshots.reserve(6);
}

struct AEMS_GUNSHOT {
    int unknown, field_04, field_08, field_0c, field_10, field_14, field_18, field_1c;
};

GunshotSoundEvent::GunshotSoundEvent(const AEMS_GUNSHOT *event) {
    field_24 = event->field_0c;
    field_28 = event->field_14;
    field_40 = event->field_10;
    field_44 = event->field_18;
    field_3c = event->field_04;
    field_48 = event->field_1c;
}

int GunshotSoundEvent::SendEvent() {
    s_soundEntries.Clear();
    int zone = g_SoundMan.soundZone;
    if (field_3c >= s_iNumGunType || zone >= 100)
        return 0;
    if (!field_38) {
        if (s_npcActiveGunshots.count == 6) {
            RemoveOldest(s_npcActiveGunshots);
        }
    } else {
        if (s_playerActiveGunshots.count == 6) {
            RemoveOldest(s_playerActiveGunshots);
        }
    }
    sprintf(s_szAliasStr, "WpnFire_%s", s_pszGunType[field_3c]);
    if (zone > 0) {
        char suffix[16];
        sprintf(suffix, "_Zone%d", zone);
        strcat(s_szAliasStr, suffix);
    }
    LookupAlias();
    if (!s_soundEntries.GetEntries().count) {
        if (zone > 0) {
            sprintf(s_szAliasStr, "WpnFire_%s", s_pszGunType[field_3c]);
            LookupAlias();
        }
        if (!s_soundEntries.GetEntries().count)
            return 0;
    }
    dwi::list<SoundEntry *> &entries = s_soundEntries.GetEntries();
    for (dwi::list<SoundEntry *>::iterator it = entries.begin(); it != entries.end(); it++) {
        (*it)->SetAzimuth(field_24);
        (*it)->SetDistance(field_28);
        (*it)->SetEmitter(emitter);
        (*it)->SetCallback((int)NotifyCallback, 2);
    }
    unsigned int handle = g_SoundMan.GetSchedule().AddSounds(s_soundEntries);
    if (handle) {
        if (!field_38)
            s_npcActiveGunshots.insert(s_npcActiveGunshots.begin(), handle);
        else
            s_playerActiveGunshots.insert(s_playerActiveGunshots.begin(), handle);
    }
    return handle;
}

int GunshotSoundEvent::EndEvent(unsigned int id) {
    if (RemoveEvent(id)) {
        g_SoundMan.GetSchedule().RemoveSound(id);
        return 0;
    }
    return 1;
}

int GunshotSoundEvent::RemoveEvent(unsigned int id) {
    typedef dwi::list<unsigned int>::iterator Iter;
    for (Iter it = s_npcActiveGunshots.begin(); it != s_npcActiveGunshots.end(); it++) {
        if (*it == id) {
            s_npcActiveGunshots.erase(it);
            return 1;
        }
    }
    for (Iter it = s_playerActiveGunshots.begin(); it != s_playerActiveGunshots.end(); it++) {
        if (*it == id) {
            s_playerActiveGunshots.erase(it);
            return 1;
        }
    }
    return 0;
}

void GunshotSoundEvent::NotifyCallback(SoundEntry *entry, SoundCBEventCode code) {
    if (code == 2) RemoveEvent(entry->eventID);
}

void ProjImpactSoundEvent::InitStaticData() {
    s_activeProjImpacts.clear();
    s_activeProjImpacts.reserve(3);
}

struct AEMS_PROJIMPACTEVENT {
    int unknown, field_04, field_08, field_0c, field_10;
};

ProjImpactSoundEvent::ProjImpactSoundEvent(const AEMS_PROJIMPACTEVENT *event) {
    field_3c = event->field_04;
    field_2c = event->field_10;
    field_24 = event->field_0c;
    field_28 = event->field_08;
}

int ProjImpactSoundEvent::SendEvent() {
    if (s_paused)
        return 0;
    s_soundEntries.Clear();
    int zone = g_SoundMan.soundZone;
    if (field_3c <= 0 || field_3c > s_iNumProjectile || field_2c > s_iNumSurface)
        return 0;
    if (s_activeProjImpacts.count == 3) {
        RemoveOldest(s_activeProjImpacts);
    }
    if (field_2c > 0) {
        sprintf(s_szAliasStr, "ProjType_%s_%s", s_pszProjectile[field_3c - 1], s_pszSurface[field_2c - 1]);
        if (zone > 0) {
            char suffix[16];
            sprintf(suffix, "_Zone%d", zone);
            strcat(s_szAliasStr, suffix);
        }
        LookupAlias();
        if (!s_soundEntries.GetEntries().count && zone > 0) {
            sprintf(s_szAliasStr, "ProjType_%s_%s", s_pszProjectile[field_3c - 1], s_pszSurface[field_2c - 1]);
            LookupAlias();
        }
    }
    if (!s_soundEntries.GetEntries().count) {
        sprintf(s_szAliasStr, "ProjType_%s", s_pszProjectile[field_3c - 1]);
        LookupAlias();
        if (!s_soundEntries.GetEntries().count)
            return 0;
    }
    dwi::list<SoundEntry *> &entries = s_soundEntries.GetEntries();
    for (dwi::list<SoundEntry *>::iterator it = entries.begin(); it != entries.end(); it++) {
        (*it)->SetAzimuth(field_24);
        (*it)->SetDistance(field_28);
        (*it)->SetEmitter(emitter);
    }
    unsigned int handle = g_SoundMan.GetSchedule().AddSounds(s_soundEntries);
    if (handle)
        s_activeProjImpacts.insert(s_activeProjImpacts.begin(), handle);
    return handle;
}

struct AEMS_OPCODESEVENT1 {
    int unknown, field_04, field_08, field_0c, field_10, field_14;
};

OpCodesSoundEvent::OpCodesSoundEvent(const AEMS_OPCODESEVENT1 *event) {
    field_30 = event->field_04;
    field_2c = event->field_08;
    field_38 = event->field_0c;
    field_24 = event->field_10;
    field_28 = event->field_14;
}

int OpCodesSoundEvent::SendEvent() {
    s_soundEntries.Clear();
    int zone = g_SoundMan.soundZone;
    if (field_30 >= s_iNumOpcode || field_2c > s_iNumSurface || zone >= 100)
        return 0;
    if (field_2c > 0) {
        sprintf(s_szAliasStr, "Mvmt_%s_%s", s_pszOpcode[field_30], s_pszSurface[field_2c - 1]);
        if (zone > 0) {
            char suffix[16];
            sprintf(suffix, "_Zone%d", zone);
            strcat(s_szAliasStr, suffix);
        }
        LookupAlias();
        if (!s_soundEntries.GetEntries().count && zone > 0) {
            sprintf(s_szAliasStr, "Mvmt_%s_%s", s_pszOpcode[field_30], s_pszSurface[field_2c - 1]);
            LookupAlias();
        }
    }
    if (!s_soundEntries.GetEntries().count) {
        sprintf(s_szAliasStr, "Mvmt_%s", s_pszOpcode[field_30]);
        LookupAlias();
        if (!s_soundEntries.GetEntries().count)
            return 0;
    }
    dwi::list<SoundEntry *> &entries = s_soundEntries.GetEntries();
    for (dwi::list<SoundEntry *>::iterator it = entries.begin(); it != entries.end(); it++) {
        (*it)->SetAzimuth(field_24);
        (*it)->SetDistance(field_28);
        (*it)->SetEmitter(emitter);
    }
    return g_SoundMan.GetSchedule().AddSounds(s_soundEntries);
}

WhizBySoundEvent::WhizBySoundEvent(const WhizBySoundEvent &other)
    : Moh3SoundEvent(other) {
    *this = other;
}

WhizBySoundEvent &WhizBySoundEvent::operator=(const WhizBySoundEvent &other) {
    field_3c = other.field_3c;
    field_40 = other.field_40;
    field_44 = other.field_44;
    field_48 = other.field_48;
    field_4c = other.field_4c;
    field_50 = other.field_50;
    return *this;
}

static inline void RemoveLastWhiz() {
    g_SoundMan.GetSchedule().RemoveSound(s_activeWhizBys.head.prev->data.field_4c);
    s_activeWhizBys.erase(s_activeWhizBys.head.prev);
}

int WhizBySoundEvent::SendEvent() {
    s_soundEntries.Clear();
    int zone = g_SoundMan.soundZone;
    // Both insertion and eviction use the tail of this list.
    if (s_activeWhizBys.count == 3)
        RemoveLastWhiz();
    strcpy(s_szAliasStr, "WhizBy");
    if (zone > 0) {
        char suffix[16];
        sprintf(suffix, "_Zone%d", zone);
        strcat(s_szAliasStr, suffix);
    }
    g_SoundMan.GetSoundEntries(s_soundEntries, GetStringCRC(s_szAliasStr));
    if (!s_soundEntries.GetEntries().count) {
        if (zone > 0) {
            strcpy(s_szAliasStr, "WhizBy");
            g_SoundMan.GetSoundEntries(s_soundEntries, GetStringCRC(s_szAliasStr));
        }
        if (!s_soundEntries.GetEntries().count)
            return 0;
    }
    field_24 = field_3c;
    for (dwi::list<SoundEntry *>::iterator it = s_soundEntries.GetEntries().begin();
         it != s_soundEntries.GetEntries().end(); it++) {
        (*it)->SetAzimuth(field_24);
        (*it)->SetDistance(field_28);
        (*it)->SetEmitter(0);
        (*it)->SetCallback((int)NotifyCallback, 10);
    }
    field_4c = g_SoundMan.GetSchedule().AddSounds(s_soundEntries);
    field_50 = MathFunRandomReal(0.0f, 1.0f) * 10.0f + 5.0f;
    int forward, backward;
    int delta = field_40 - field_3c;
    if (delta > 0) {
        forward = delta;
        backward = 65535 - delta;
    } else {
        forward = 65535 + delta;
        backward = -delta;
    }
    // The original wraps at 65535, including the end point.
    if (forward < backward)
        field_44 = (forward + field_50 * 0.5f) / field_50;
    else
        field_44 = -(backward + field_50 * 0.5f) / field_50;
    field_48 = (field_28 + field_28) / field_50;
    if (field_4c)
        s_activeWhizBys.push_back(*this);
    return field_4c;
}

static inline float LargerDistance(float a, float b) {
    return !(a <= b) ? a : b;
}

static inline int SoundID(SoundEntry *entry) { return entry->eventID; }

void WhizBySoundEvent::NotifyCallback(SoundEntry *entry, SoundCBEventCode code) {
    dwi::list<WhizBySoundEvent>::iterator it;
    if (s_paused)
        return;
    for (it = s_activeWhizBys.begin(); it != s_activeWhizBys.end(); it++) {
        if ((*it).field_4c == SoundID(entry))
            break;
    }
    if (it == s_activeWhizBys.end())
        return;
    if (code == 8) {
        if (!((*it).field_50 <= 0.0f)) {
            bool before = (*it).field_24 < (*it).field_40;
            (*it).field_24 += (*it).field_44;
            if (before != ((*it).field_24 < (*it).field_40))
                (*it).field_24 = (*it).field_40;
            if ((*it).field_24 < 0) {
                (*it).field_24 += 65535;
                if (before == ((*it).field_24 < (*it).field_40))
                    (*it).field_24 = (*it).field_40;
            } else if ((*it).field_24 > 65535) {
                (*it).field_24 -= 65535;
                if (before == ((*it).field_24 < (*it).field_40))
                    (*it).field_24 = (*it).field_40;
            }
            (*it).field_28 -= (*it).field_48;
            entry->SetAzimuth((*it).field_24);
            float distance = (*it).field_28;
            entry->SetDistance(LargerDistance(distance, -distance));
            (*it).field_50 -= entry->callbackDelta;
        }
    } else if (code == 2) {
        s_activeWhizBys.erase(it);
    }
}

void WhizBySoundEvent::InitStaticData() {
    s_activeWhizBys.clear();
    s_activeWhizBys.reserve(3);
}

struct AEMS_RELOADEVENT1 {
    int unknown, field_04, field_08, field_0c;
};

ReloadSoundEvent::ReloadSoundEvent(const AEMS_RELOADEVENT1 *event) {
    field_30 = event->field_04;
    field_24 = event->field_08;
    field_28 = event->field_0c;
}

int ReloadSoundEvent::SendEvent() {
    s_soundEntries.Clear();
    int zone = g_SoundMan.soundZone;
    if (field_30 >= s_iNumWeaponReload || zone >= 100)
        return 0;
    sprintf(s_szAliasStr, "WpnRld_%s", s_pszWeaponReload[field_30]);
    if (zone > 0) {
        char suffix[16];
        sprintf(suffix, "_Zone%d", zone);
        strcat(s_szAliasStr, suffix);
    }
    LookupAlias();
    if (!s_soundEntries.GetEntries().count) {
        if (zone > 0) {
            sprintf(s_szAliasStr, "WpnRld_%s", s_pszWeaponReload[field_30]);
            LookupAlias();
        }
        if (!s_soundEntries.GetEntries().count)
            return 0;
    }
    dwi::list<SoundEntry *> &entries = s_soundEntries.GetEntries();
    for (dwi::list<SoundEntry *>::iterator it = entries.begin(); it != entries.end(); it++) {
        (*it)->SetAzimuth(field_24);
        (*it)->SetDistance(field_28);
        (*it)->SetEmitter(emitter);
    }
    return g_SoundMan.GetSchedule().AddSounds(s_soundEntries);
}

struct AEMS_AIVOCALSEVENT1 {
    int unknown, field_04, field_08, field_0c, field_10;
};

AiVocalsSoundEvent::AiVocalsSoundEvent(const AEMS_AIVOCALSEVENT1 *event) {
    field_3c = event->field_04;
    field_24 = event->field_0c;
    field_28 = event->field_10;
    field_40 = event->field_08;
}

int AiVocalsSoundEvent::GetSoundEntries(bool &repeated) {
    int result;
    int tries = 0;
    do {
        s_soundEntries.Clear();
        result = g_SoundMan.GetSoundEntries(s_soundEntries, GetStringCRC(s_szAliasStr));
        dwi::list<SoundEntry *> &entries = s_soundEntries.GetEntries();
        dwi::list<SoundEntry *>::iterator first = entries.begin();
        if (first == entries.end() ||
            !g_npcVocalMan.HasVocalPlayedRecently((*first)->patch, (*first)->bankMask)) {
            repeated = false;
            break;
        }
        ++tries;
    } while (tries < 5);
    if (tries == 5) repeated = true;
    return result;
}

static inline void SetRemaining(RecentSoundRecord &recent, float gate) { recent.remaining = gate; }

int AiVocalsSoundEvent::SendEvent() {
    s_soundEntries.Clear();
    int zone = g_SoundMan.soundZone;
    if (field_3c >= s_iNumAIState || field_40 >= s_iNumVoiceType || zone > 99)
        return 0;
    int type = 1;
    if (field_3c == 0)
        type = 2;
    else if (field_3c == 1)
        type = 4;
    int playing = g_npcVocalMan.GetVocalTypePlaying(emitter->GetObjRef());
    if ((type == 1 && playing) || (type == 2 && playing == 3))
        return 0;
    sprintf(s_szAliasStr, "%s_%s", s_pszVoiceType[field_40], s_pszAIState[field_3c]);
    if (zone > 0) {
        char suffix[16];
        sprintf(suffix, "_Zone%d", zone);
        strcat(s_szAliasStr, suffix);
    }
    bool skip = false;
    GetSoundEntries(skip);
    if (!s_soundEntries.GetEntries().count) {
        if (zone > 0) {
            sprintf(s_szAliasStr, "%s_%s", s_pszVoiceType[field_40], s_pszAIState[field_3c]);
            GetSoundEntries(skip);
        }
        if (!s_soundEntries.GetEntries().count)
            return 0;
    }
    if (skip)
        return 0;
    dwi::list<SoundEntry *> &entries = s_soundEntries.GetEntries();
    for (dwi::list<SoundEntry *>::iterator it = entries.begin(); it != entries.end(); it++) {
        (*it)->SetAzimuth(field_24);
        (*it)->SetDistance(field_28);
        (*it)->SetCallback((int)NotifyCallback, 2);
        (*it)->SetEmitter(emitter);
    }
    SoundEntryPool &pool = s_soundEntries;
    unsigned int handle = g_SoundMan.GetSchedule().AddSounds(pool);
    if (handle) {
        dwi::list<SoundEntry *>::iterator first = s_soundEntries.GetEntries().begin();
        NPCVocalData voice;
        RecentSoundRecord recent;
        voice.object = (ISceneNode *)emitter->GetObjRef();
        voice.type = type;
        voice.handle = handle;
        // State 13 uses the shorter recent-playback interval as well.
        if (type == 1) {
            SetGate(voice, 299.69998f);
            if (field_3c == 13)
                SetRemaining(recent, 299.69998f);
            else
                SetRemaining(recent, 1798.19995f);
        } else {
            SetGate(voice, 0.0f);
            SetRemaining(recent, 299.69998f);
        }
        recent.patch = (*first)->patch;
        recent.bankMask = (*first)->bankMask;
        g_npcVocalMan.AddOrReplaceVocal(voice, &recent);
    }
    return handle;
}

int AiVocalsSoundEvent::EndEvent(unsigned int id) {
    g_npcVocalMan.RemoveVocal(id, 1);
    return 0;
}

void AiVocalsSoundEvent::NotifyCallback(SoundEntry *entry, SoundCBEventCode code) {
    if (code == 2) g_npcVocalMan.StartGateCountdown(entry->eventID);
}

void AmbientStreamSoundEvent::InitStaticData() {
    s_entries.clear();
    s_entries.reserve(16);
    s_ActiveAmbiences.clear();
    s_ActiveAmbiences.reserve(2);
}

int AmbientStreamSoundEvent::SendEvent() {
    s_soundEntries.Clear();
    s_ActiveAmbiences.clear();
    g_SoundMan.GetSoundEntries(s_soundEntries, selectedTrack);
    if (!s_soundEntries.GetEntries().count)
        return 0;
    if (s_soundEntries.GetEntries().count > 1) {
        DebugMsg("ERROR!!! CAN ONLY HAVE 1 ENTRY PER STREAM ALIAS!!!\n");
        return 0;
    }
    dwi::list<SoundEntry *>::iterator it = s_soundEntries.GetEntries().begin();
    (*it)->SetVolume((*it)->volumeLimit * volume);
    (*it)->field_04 = 0;
    (*it)->spatial = 0;
    unsigned int result = g_SoundMan.GetSchedule().AddSounds(s_soundEntries);
    currentTrack = selectedTrack;
    if (result)
        s_ActiveAmbiences.insert(s_ActiveAmbiences.begin(), result);
    return result;
}

static inline void RecordHandle(dwi::list<unsigned int> &handles, const unsigned int &handle) {
    handles.insert(handles.begin(), handle);
}

int AmbientStreamSoundEvent::UpdateEvent(unsigned int handle, int flags) {
    int result = handle;
    s_soundEntries.Clear();
    s_entries.clear();
    if ((flags & 1) && selectedTrack != currentTrack) {
        if (s_ActiveAmbiences.count == 2)
            RemoveOldest(s_ActiveAmbiences);
        dwi::list<SoundEntry *> &active = s_entries;
        g_SoundMan.GetSchedule().GetSoundEntries(handle, active);
        if (s_entries.count > 0) {
            dwi::list<SoundEntry *>::iterator old = s_entries.begin();
            (*old)->SetFade((*old)->volume, 0.0f, true);
        }
        int status = g_SoundMan.GetSoundEntries(s_soundEntries, selectedTrack);
        if (s_soundEntries.GetEntries().count != 1) {
            if (s_soundEntries.GetEntries().count > 1) {
                DebugMsg("SOUND WARNING! %d SOUND ENTRIES EXIST FOR AMBIENT STREAM ALIAS %X. MUST ONLY BE 1. BAILING OUT!\n", s_soundEntries.GetEntries().count, selectedTrack);
            } else {
                if (status == -2)
                    DebugMsg("AmbientStreamSoundEvent: alias (CRC = %x) found but desired bank is not loaded.\n", selectedTrack);
                else if (status == -1)
                    DebugMsg("AmbientStreamSoundEvent: alias (CRC = %x) not found", selectedTrack);
                else if (status == 0)
                    DebugMsg("AmbientStreamSoundEvent: alias (CRC = %x) not played on purpose, Percent Play", selectedTrack);
                DebugMsg("SOUND WARNING! ZERO SOUND ENTRIES EXIST FOR AMBIENT STREAM ALIAS %X. MUST BE 1 AT LEAST 1. BAILING OUT!\n", selectedTrack);
            }
            return 1;
        }
        dwi::list<SoundEntry *>::iterator next = s_soundEntries.GetEntries().begin();
        float target = (*next)->volumeLimit * volume;
        (*next)->SetVolume(0.0f);
        (*next)->SetFade(0.0f, target, false);
        (*next)->field_04 = 0;
        (*next)->spatial = 0;
        result = g_SoundMan.GetSchedule().AddSounds(s_soundEntries);
        currentTrack = selectedTrack;
        // The input handle controls insertion even if scheduling returned zero.
        if (handle)
            RecordHandle(s_ActiveAmbiences, result);
    }
    if (flags & 2) {
        s_entries.clear();
        dwi::list<SoundEntry *> &active = s_entries;
        g_SoundMan.GetSchedule().GetSoundEntries(handle, active);
        for (dwi::list<SoundEntry *>::iterator it = s_entries.begin(); it != s_entries.end(); it++)
            (*it)->SetVolume((*it)->volumeLimit * volume);
    }
    return result;
}

void AmbientStreamSoundEvent::Pause(bool pause) {
    dwi::list<SoundEntryStream *> storage;
    storage.reserve(10);
    dwi::list<SoundEntryStream *> &streams = storage;

    g_SoundMan.GetSchedule().GetAllStreams(streams);
    SNDSYS_entercritical();
    for (dwi::list<SoundEntryStream *>::iterator it = storage.begin(); it != storage.end(); it++) {
        SoundEntryStream *stream = *it;
        if (pause == true) {
            stream->SetNormSndVol(0.0f);
            stream->SetSndPitch(0);
        } else {
            stream->SetUnPauseVolumes(volume);
        }
    }
    SNDSYS_leavecritical();
}

struct AEMS_VEHICLEMOVEMENTEVENT {
    int unknown, state, vehicle, mode, oneShot, changes;
};

VehicleMvmtSoundEvent::VehicleMvmtSoundEvent(const AEMS_VEHICLEMOVEMENTEVENT *event) {
    state = event->state;
    vehicle = event->vehicle;
    mode = event->mode;
    oneShot = event->oneShot != 0;
    field_4c = event->changes;
    basePitch = 4096;
    speed = 0.0f;
    id = 0;
    handle = 0;
    field_60 = 0.0f;
    field_64 = 0;
}

VehicleMvmtSoundEvent::VehicleMvmtSoundEvent(const VehicleMvmtSoundEvent &other)
    : Moh3SoundEvent(other) {
    *this = other;
}

VehicleMvmtSoundEvent &VehicleMvmtSoundEvent::operator=(const VehicleMvmtSoundEvent &other) {
    state = other.state;
    vehicle = other.vehicle;
    mode = other.mode;
    oneShot = other.oneShot;
    field_4c = other.field_4c;
    basePitch = other.basePitch;
    speed = other.speed;
    id = other.id;
    handle = other.handle;
    field_60 = other.field_60;
    field_64 = other.field_64;
    source.SetSceneNode(other.source.node.Get());
    return *this;
}

void VehicleMvmtSoundEvent::SetEmitter(SoundEmitter *value) {
    emitter = &source;
    source.SetSceneNode(((SceneNodeSoundEmitter *)value)->node.Get());
}

int VehicleMvmtSoundEvent::CheckValidInputs() {
    ISceneNode *object = source.node.Get();
    if (vehicle >= s_iNumVehicle || vehicle >= s_iNumPitchAdjust ||
        state >= s_iNumVehicleState || g_SoundMan.soundZone >= 100 || object == 0)
        return 0;
    return 1;
}

unsigned int VehicleMvmtSoundEvent::AddSoundsToScheduler(SoundEntryPool &pool) const {
    GetSoundEntries(pool);
    if (!pool.GetEntries().count) return 0;
    for (dwi::list<SoundEntry *>::iterator it = pool.GetEntries().begin();
         it != pool.GetEntries().end(); it++) {
        (*it)->SetCallback((int)NotifyCallback, 8);
        (*it)->SetEmitter(&source);
    }
    return g_SoundMan.GetSchedule().AddSounds(pool);
}

void VehicleMvmtSoundEvent::GetSoundEntries(SoundEntryPool &pool) const {
    char alias[256];
    int zone = g_SoundMan.soundZone;
    sprintf(alias, "Veh_%s_%s", s_pszVehicle[vehicle], s_pszVehicleStates[state]);
    if (zone > 0) {
        char suffix[16];
        sprintf(suffix, "_Zone%d", zone);
        strcat(alias, suffix);
    }
    g_SoundMan.GetSoundEntries(pool, GetStringCRC(alias));
    if (!pool.GetEntries().count && zone > 0) {
        sprintf(alias, "Veh_%s_%s", s_pszVehicle[vehicle], s_pszVehicleStates[state]);
        g_SoundMan.GetSoundEntries(pool, GetStringCRC(alias));
    }
}

int VehicleMvmtSoundEvent::ComputePitch(float value) {
    float pitch = basePitch;
    float percent = s_pitchAdjustTable[vehicle].percent;
    float reference = s_pitchAdjustTable[vehicle].speed;
    float minPitch = pitch * (100.0f - percent) * 0.01f;
    float maxPitch = pitch * (100.0f + percent) * 0.01f;
    float minSpeed = reference * (100.0f - percent) * 0.01f;
    float maxSpeed = reference * (100.0f + percent) * 0.01f;
    float result = (maxPitch - minPitch) * (value - minSpeed) / (maxSpeed - minSpeed) + minPitch;
    if (!(result > maxPitch)) {
        if (!(result >= minPitch)) result = minPitch;
        return (int)result;
    }
    return (int)maxPitch;
}

int VehicleMvmtSoundEvent::SendEvent() {
    if (CheckValidInputs() != 1) return 0;
    speed = GetObjSpeed();
    if (!(speed <= 0.0f)) state = 2;
    if (oneShot) {
        if (!mode) PlayOneshotSound();
    } else {
        if (mode < 2) UpdateVehicleSound(2);
    }
    unsigned int next = s_vehSoundMan.nextID++;
    id = next;
    s_vehSoundMan.AddVehicleMvmtSound(*this);
    return id;
}

void VehicleMvmtSoundEvent::UpdateVehicleSound(int flags) {
    typedef dwi::list<SoundEntry *>::iterator Iter;
    if (flags & 1) {
        s_soundEntries.Clear();
        dwi::list<SoundEntry *> &active = s_entries;
        g_SoundMan.GetSchedule().GetSoundEntries(handle, active);
        for (Iter it = active.begin(); it != s_entries.end(); it++)
            (*it)->field_4c = 1;
        handle = 0;
    }
    if (flags & 2) {
        s_soundEntries.Clear();
        handle = AddSoundsToScheduler(s_soundEntries);
        if (handle) {
            basePitch = 0;
            for (Iter it = s_soundEntries.begin(); it != s_soundEntries.end(); it++)
                basePitch += (*it)->pitch;
            basePitch /= s_soundEntries.count;
        }
    }
}

static inline VehicleMvmtSoundMan::Iterator RemoveVehicle(VehicleMvmtSoundMan::Iterator it) {
    return s_vehSoundMan.sounds.erase(it);
}

int VehicleMvmtSoundEvent::UpdateEvent(unsigned int key) {
    VehicleMvmtSoundMan::Iterator it = s_vehSoundMan.FindVehicleMvmtSound(key);
    if (it == s_vehSoundMan.sounds.end()) return 1;
    if (!field_4c) return 0;
    if (!(*it).source.node.Get()) {
        (*it).UpdateVehicleSound(1);
        RemoveVehicle(it);
        return 1;
    }
    int flags = 0;
    if ((field_4c & 1) && (*it).state != state) {
        (*it).state = state;
        flags = 3;
    }
    if ((field_4c & 2) && (*it).vehicle != vehicle) {
        (*it).vehicle = vehicle;
        flags = 3;
    }
    if ((field_4c & 4) && (*it).mode != mode) {
        if (!(*it).oneShot) {
            if ((*it).mode == 2 && mode < 2) flags = 2;
            else if ((*it).mode < 2 && mode == 2) flags = 1;
        }
        (*it).mode = mode;
    }
    field_4c = 0;
    if ((*it).oneShot) {
        if (!mode) (*it).PlayOneshotSound();
    } else {
        (*it).UpdateVehicleSound(flags);
        if ((*it).state == 6) RemoveVehicle(it);
    }
    return 0;
}

void VehicleMvmtSoundEvent::PlayOneshotSound() {
    CStaticObject *object = source.node->AsStaticObject();
    if (field_64)
        return;
    float relative = GetStaticObjSpeedRelativeToPlayer(object) * 67.0f;
    const char *band = 0;
    if (!(relative >= 10.0f)) {
        oneShot = 0;
        state = 2;
        UpdateVehicleSound(3);
        return;
    }
    if (!(relative >= 20.0f))
        band = s_pszVehicleDoppler[0];
    else if (!(relative >= 48.0f))
        band = s_pszVehicleDoppler[1];
    else if (!(relative >= 81.0f))
        band = s_pszVehicleDoppler[2];
    else
        band = s_pszVehicleDoppler[3];
    char alias[256];
    sprintf(alias, "%s_%s", s_pszVehicle[vehicle], band);
    s_soundEntries.Clear();
    g_SoundMan.GetSoundEntries(s_soundEntries, GetStringCRC(alias));
    if (!s_soundEntries.GetEntries().count)
        return;
    for (dwi::list<SoundEntry *>::iterator it = s_soundEntries.GetEntries().begin();
         it != s_soundEntries.GetEntries().end(); it++) {
        (*it)->SetCallback((int)NotifyCallback, 2);
        (*it)->SetEmitter(&source);
    }
    handle = g_SoundMan.GetSchedule().AddSounds(s_soundEntries);
    if (handle)
        field_64 = 1;
}

int VehicleMvmtSoundEvent::EndEvent(unsigned int key) {
    VehicleMvmtSoundMan::Iterator it = s_vehSoundMan.FindVehicleMvmtSound(key);
    if (it == s_vehSoundMan.sounds.end()) return 1;
    g_SoundMan.GetSchedule().RemoveSound((*it).handle);
    RemoveVehicle(it);
    return 0;
}

float VehicleMvmtSoundEvent::GetObjSpeed() const {
    return GetStaticObjSpeed(source.node->AsStaticObject()) * 67.0f;
}

void VehicleMvmtSoundEvent::NotifyCallback(SoundEntry *entry, SoundCBEventCode code) {
    if (s_paused)
        return;
    VehicleMvmtSoundMan::Iterator it = s_vehSoundMan.FindVehicleMvmtSoundBySoundHandle(entry->eventID);
    if (it == s_vehSoundMan.sounds.end())
        return;
    if (!(*it).source.node.Get()) {
        (*it).UpdateVehicleSound(1);
        RemoveVehicle(it);
        return;
    }
    if (code == 8) {
        float speed = (*it).GetObjSpeed();
        if (!(speed <= 0.0f)) {
            if ((*it).state == 0 || (*it).state == 4) {
                (*it).state = 2;
                (*it).UpdateVehicleSound(3);
            }
        } else if ((*it).state == 2 && speed == 0.0f) {
            if (!((*it).field_60 <= 15.0f)) {
                (*it).field_60 = 0.0f;
                (*it).state = 4;
                (*it).UpdateVehicleSound(3);
            } else {
                (*it).field_60 += entry->callbackDelta;
            }
        }
        if (!(speed <= 0.0f)) {
            dwi::list<SoundEntry *>::iterator sound;
            dwi::list<SoundEntry *> &active = s_entries;
            g_SoundMan.GetSchedule().GetSoundEntries((*it).handle, active);
            for (sound = s_entries.begin(); sound != s_entries.end(); sound++) {
                int pitch = (*it).ComputePitch(speed);
                (*sound)->SetPitch(pitch);
            }
        }
        (*it).speed = speed;
    } else if (code == 2) {
        (*it).field_64 = 0;
    }
}

void VehicleMvmtSoundEvent::InitStaticData() {
    s_entries.clear();
    s_entries.reserve(16);
}

VehicleMvmtSoundMan::Iterator VehicleMvmtSoundMan::FindVehicleMvmtSound(unsigned int id) {
    Iterator it(0);
    it = sounds.begin();
    while (it != sounds.end()) {
        if ((*it).id != id)
            it++;
        else
            break;
    }
    return it;
}

VehicleMvmtSoundMan::Iterator VehicleMvmtSoundMan::FindVehicleMvmtSoundBySoundHandle(unsigned int handle) {
    Iterator it(0);
    it = sounds.begin();
    while (it != sounds.end()) {
        if ((*it).handle != handle)
            it++;
        else
            break;
    }
    return it;
}

void VehicleMvmtSoundMan::AddVehicleMvmtSound(VehicleMvmtSoundEvent &event) {
    sounds.push_back(event);
}

int ChangeWeaponSoundEvent::SendEvent() {
    s_soundEntries.Clear();
    int zone = g_SoundMan.soundZone;
    if (field_3c >= s_iNumGunType || zone >= 100)
        return 0;
    sprintf(s_szAliasStr, "WpnSlct_%s", s_pszGunType[field_3c]);
    if (zone > 0) {
        char suffix[16];
        sprintf(suffix, "_Zone%d", zone);
        strcat(s_szAliasStr, suffix);
    }
    LookupAlias();
    if (!s_soundEntries.GetEntries().count) {
        if (zone > 0) {
            sprintf(s_szAliasStr, "WpnSlct_%s", s_pszGunType[field_3c]);
            LookupAlias();
        }
        if (!s_soundEntries.GetEntries().count)
            return 0;
    }
    dwi::list<SoundEntry *> &entries = s_soundEntries.GetEntries();
    for (dwi::list<SoundEntry *>::iterator it = entries.begin(); it != entries.end(); it++) {
        (*it)->SetAzimuth(field_24);
        (*it)->SetDistance(field_28);
        (*it)->SetEmitter(emitter);
    }
    return g_SoundMan.GetSchedule().AddSounds(s_soundEntries);
}
