// A sound buss (cSoundBuss.cpp): a list of timed volume changes for the sounds that name it. AI-assisted reconstruction from
// GR8E69; see docs/Sound.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "SoundBuss.h"
#include "SoundManager.h"
#include <string.h>

cSoundBuss::cSoundBuss() {
    active = 0;
    volume = 1.0f;
    currentEvent = 0;
    eventCount = 0;
}

long long MathFunRandomI64(long long, long long);
float MathFunRandomRealSigned(float, float);

int cSoundBuss::SetSoundBuss(unsigned int, unsigned char *row, ColumnMap *columns, int count) {
    int byteValue = 0, shortValue = 0;
    float realValue;
    int index = 0;
    BussEvent event;
    memset(&event, 0, sizeof(event));
    for (int i = 0; i < count; i++) {
        unsigned char *field = row + columns[i].offset;
        switch ((unsigned int)columns[i].type) {
        case 0:
        case 1: byteValue = *(signed char *)field; break;
        case 2: shortValue = *(short *)field; break;
        case 5: realValue = *(float *)field; break;
        }
        switch (columns[i].nameCRC) {
        case 0x93aa5f9d: event.minTime = shortValue; break;
        case 0xafa760c4: event.maxTime = shortValue; break;
        case 0x4598fa70:
            realValue = byteValue * 0.01f;
            event.minTarget = realValue;
            break;
        case 0x7995c529:
            realValue = byteValue * 0.01f;
            event.maxTarget = realValue;
            break;
        case 0xa6f1530e: index = byteValue; break;
        }
    }
    event.timeValue = MathFunRandomI64(event.minTime, event.maxTime);
    event.target = MathFunRandomRealSigned(event.minTarget, event.maxTarget);
    InsertSoundBus(&event, index);
    return 1;
}

bool cSoundBuss::ActivateBuss() {
    short wasActive = active;
    if (!wasActive) {
        currentEvent = wasActive;
        active = 1;
        clock = 0.0f;
        return true;
    }
    return false;
}

int cSoundBuss::UpdateBussEntry(SoundEntry *entry) {
    bool associated = false;
    if (!active) return 0;
    for (int i = 0; i < 8; ++i) {
        if (crc == entry->bussCRCs[i]) {
            associated = true;
            break;
        }
    }
    if (!associated) return 0;
    if (!(clock >= events[currentEvent].timeValue)) {
        if (!entry->bussStepReady) {
            float fade = events[currentEvent].target;
            float volume = entry->volume;
            entry->bussStep = (entry->volumeLimit * fade - volume) / events[currentEvent].timeValue;
            entry->bussStepReady = 1;
        }
        entry->SetVolume(entry->volume + entry->bussStep);
    }
    if (!(clock <= events[currentEvent].time)) entry->bussStepReady = 0;
    return 1;
}

int cSoundBuss::RetroFit(SoundEntry *entry) {
    bool associated = false;
    for (int i = 0; i < 8; ++i) {
        unsigned int candidate = entry->bussCRCs[i];
        if (crc == candidate) {
            associated = true;
            break;
        }
    }
    if (!associated || !active) return 0;
    for (int j = 0; j < currentEvent; ++j)
        entry->SetVolume(entry->volumeLimit * events[j].target);
    entry->bussStep = (entry->volumeLimit * events[currentEvent].target - entry->volume)
                      / events[currentEvent].timeValue;
    entry->bussStepReady = 1;
    entry->SetVolume(clock * entry->bussStep + entry->volume);
    return 1;
}

void cSoundBuss::InsertSoundBus(BussEvent *event, int index) {
    if (index < 8) {
        int size = sizeof(BussEvent);
        BussEvent *slot = &events[index];
        memcpy(slot, event, size);
        events[index].time = events[index].timeValue;
        ++eventCount;
    }
}

void cSoundBuss::IncrementClock(float elapsed) {
    if (active && !(clock <= events[currentEvent].time)) {
        currentEvent++;
        if (currentEvent < eventCount) {
            clock = 0.0f;
        } else {
            active = 0;
            volume = events[currentEvent - 1].target;
        }
    }
    clock += elapsed;
}

void cSoundBuss::DeactivateBuss() {
    if (active) {
        active = 0;
        volume = events[currentEvent].target;
    }
}
