// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundManager.h"
#include "SoundBuss.h"
#include <string.h>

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
        case 5: memcpy(&realValue, field, sizeof(realValue)); break;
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
