// AI-assisted GR8E69 view. Record and field names are descriptive.
#ifndef GAME_ALARM_LIST_H
#define GAME_ALARM_LIST_H

#include "DwiList.h"

class ISceneNode;
struct BSObject;

struct AlarmRecord {
    AlarmRecord() : alarm(0), occupant(0) {}
    ISceneNode *alarm;
    BSObject *occupant;
};

typedef dwi::list<AlarmRecord> AlarmList;
extern AlarmList g_alarms;

typedef char AlarmRecordSize[sizeof(AlarmRecord) == 8 ? 1 : -1];

#endif
