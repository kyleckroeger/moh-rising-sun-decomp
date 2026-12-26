// GameSettingsSave.cpp: a part of GameSettings.cpp, which says why the file is split. It stores the level state in a save,
// serializes values, and runs the save points.
// AI-assisted GR8E69 reconstruction. See docs/research/frontend-popup-list.md.
#include "GameSettingsViews.h"
#include <stdio.h>
#include "Fog.h"
#include "Objectives.h"
#include "PlayerObject.h"
#include "TriggerObject.h"
#include "SoundAmbience.h"
#include "CVector3.h"
#include "CQuaternion.h"
#include "CMatrix.h"
#include "SaveGameKeyboardPopup.h"

void CGameSettings::StoreSaveData(unsigned int slot, unsigned int player) {
    slotBackupSlot = slot;
    slotBackupPlayer = player;
    profile->profiles[profile->profileIndex[player]].currentSaveSlot = slot;
    StoreSaveData(true);
    profile->saveData.saveTime = Timestamp::Now();
    slotBackup = profile->profiles[profile->profileIndex[player]].saves[slot];
    slotBackupValid = 1;
    profile->profiles[profile->profileIndex[player]].saves[slot] = profile->saveData;
}
void CGameSettings::StoreSaveData(bool serialize) {
    SoundGetOneShotBankID(profile->saveData.oneShotBank);
    SoundGetAmbientTrackEvent(profile->saveData.ambientTrack);
    SoundGetMusicEventID(profile->saveData.musicEvent);
    if (serialize && profile->saveData.savePointID) {
        serializeMode = 1;
        profile->saveData.buffer.SaveBegin();
        g_Objectives.Serialize();
        SerializeValue(g_NumPlayers, 4);
        for (int i = 0; i < g_NumPlayers; i++) g_scene.GetPlayer(i)->StoreSaveData();
        float start = g_fog.start;
        float end = g_fog.end;
        CColor colour = g_fog.colour;
        SerializeValue(start);
        SerializeValue(end);
        SerializeValue(((unsigned char *)&colour)[0]);
        SerializeValue(((unsigned char *)&colour)[1]);
        SerializeValue(((unsigned char *)&colour)[2]);
        SerializeValue(((unsigned char *)&colour)[3]);
        TriggerObject::Save();
        printf("<!!!> The bitstream required %d bytes.\n", profile->saveData.buffer.Used());
        profile->saveData.buffer.SaveEnd();
        serializeMode = 0;
    }
    levelStartData = profile->saveData;
}

void CGameSettings::Validate() {}
void CGameSettings::SerializeValue(unsigned int &value, unsigned int bits) {
    if (serializeMode == 1 || serializeMode == 3) profile->saveData.buffer.Save(value, bits);
    else if (serializeMode == 2) value = profile->saveData.buffer.Load(bits);
}
void CGameSettings::SerializeValue(int &value, unsigned int bits) { SerializeValue((unsigned int &)value, bits); }
void CGameSettings::SerializeValue(unsigned char &value) {
    unsigned int temp = value;
    unsigned int &ref = temp;
    SerializeValue(ref, 9);
    value = ref;
}
void CGameSettings::SerializeValue(bool &value) {
    if (serializeMode == 1 || serializeMode == 3) profile->saveData.buffer.Save(value, 1);
    else if (serializeMode == 2) value = profile->saveData.buffer.Load(1) != 0;
}
void CGameSettings::SerializeValue(float &value) { SerializeValue((unsigned int &)value, 32); }
void CGameSettings::SerializeValue(CVector3 &v) {
    SerializeValue(v.x);
    SerializeValue(v.y);
    SerializeValue(v.z);
}
void CGameSettings::SerializeValue(CQuaternion &q) {
    SerializeValue(q.x);
    SerializeValue(q.y);
    SerializeValue(q.z);
    SerializeValue(q.w);
}

// Inferred view of a matrix as its sixteen numbers.
struct MatrixValues { float value[16]; };

void CGameSettings::SerializeDelta(const CMatrix &base, CMatrix &value) {
    const MatrixValues &defaults = reinterpret_cast<const MatrixValues &>(base);
    MatrixValues &values = reinterpret_cast<MatrixValues &>(value);
    bool same = true;
    if (SerializingOut()) {
        for (unsigned int i = 0; i < 16; ++i) {
            if (defaults.value[i] != values.value[i]) { same = false; break; }
        }
    }
    SerializeValue(same);
    if (!same) {
        for (unsigned int i = 0; i < 16; ++i) {
            bool changed = false;
            if (SerializingOut() && defaults.value[i] != values.value[i]) changed = true;
            SerializeValue(changed);
            if (changed) SerializeValue(values.value[i]);
        }
    }
}

int CGameSettings::SerializingIn() const { return serializeMode == 2; }
int CGameSettings::SerializingOut() const { return serializeMode == 1; }
static int g_bSavePointSoft[32];
static int g_uSavePointID[32];
static int findSavePointSlot(int id) {
    int i;
    for (i = 0; i < 32; i++) if (g_uSavePointID[i] == id) return i;
    for (i = 0; i < 32; i++) if (g_uSavePointID[i] == 0) return i;
    return -1;
}
void CGameSettings::RegisterSavePoint(int id, bool soft) {
    int slot = findSavePointSlot(id);
    g_bSavePointSoft[slot] = soft;
    g_uSavePointID[slot] = id;
}
void CGameSettings::TriggerSavePointResponse(int id, bool soft) {
    if (APlayerStartExistsForSavePoint(id)) {
        savePointPending = 1;
        savePointSoft = soft;
        profile->saveData.savePointID = (unsigned char)id;
    }
}

void CGameSettings::PerformSavePointResponse() {
    if (savePointPending) {
        if (savePointSoft) {
            StoreSaveData(true);
        } else {
            if (g_PauseScreen.paused)
                return;
            int saved = g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].saveNamed;
            if (!saved)
                CSaveGameKeyboardPopup::Instance()->CreateName();
            if (g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].saveNamed)
                g_PauseScreen.PushSaveScreen();
        }
        savePointPending = 0;
        savePointSoft = 0;
    }
}

SSaveData *CGameSettings::GetSaveData(unsigned int slot, unsigned int player) const {
    return &profile->profiles[profile->profileIndex[player]].saves[slot];
}
void CGameSettings::SetCurrentCompartmentID(unsigned int player, int id) { profile->saveData.compartmentID[player] = id; }
int CGameSettings::GetCurrentCompartmentID(unsigned int player) const { return profile->saveData.compartmentID[player]; }
int CGameSettings::GetCurrentOneShotBankID() { return profile->saveData.oneShotBank; }
int CGameSettings::GetCurrentSavePointID() const { return profile->saveData.savePointID; }
