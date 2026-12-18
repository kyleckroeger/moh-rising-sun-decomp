// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundEventLists.h"
#include "SoundEntryPool.h"
#include "StringCRC.h"
#include "MathFun.h"

extern "C" int sprintf(char *, const char *, ...);
extern "C" char *strcat(char *, const char *);
extern "C" void *memcpy(void *, const void *, unsigned int);
extern SoundEntryPool s_soundEntries;
extern char s_szAliasStr[256];
extern dwi::list<WhizBySoundEvent> s_activeWhizBys;

static const char zoneSuffix[] __attribute__((section(".rodata.zone"), aligned(4))) = "_Zone%d";
static const char baseAlias[] __attribute__((section(".rodata.whiz"), aligned(4))) = "WhizBy";
static const float startTime[] __attribute__((section(".rodata.whiz"), aligned(4))) = {0.0f};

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
    memcpy(s_szAliasStr, baseAlias, sizeof(baseAlias));
    if (zone > 0) {
        char suffix[16];
        sprintf(suffix, zoneSuffix, zone);
        strcat(s_szAliasStr, suffix);
    }
    g_SoundMan.GetSoundEntries(s_soundEntries, GetStringCRC(s_szAliasStr));
    if (!s_soundEntries.GetEntries().count) {
        if (zone > 0) {
            memcpy(s_szAliasStr, baseAlias, sizeof(baseAlias));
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
    field_50 = MathFunRandomReal(startTime[0], 1.0f) * 10.0f + 5.0f;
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
