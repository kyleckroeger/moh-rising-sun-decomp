// AI-assisted reconstruction from GR8E69 bsschedule.cpp, adapted from Frontline's bsschedule.cpp (CC0).
// See docs/research/frontline-schedules.md for target-specific layout evidence.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "ScriptSchedule.h"
#include "ScriptSystem.h"
#include "ScriptTimers.h"
#include "Toilet.h"

struct BSScheduleRegistrationRecord_struct {
    BSObject *object;
    unsigned int identity;
    int args[5];
    BSScheduleRegistrationRecord_struct *next;
    BSScheduleRegistrationRecord_struct *prev;
    bool once;
    unsigned short event;
};
typedef BSScheduleRegistrationRecord_struct Record;
typedef char RegistrationStrideCheck[sizeof(Record) == 44 ? 1 : -1];

static Record *g_AllRecords = 0;
static Record *g_FreeRecordList = 0;
static int g_numRecords = 0;
Record *GetFreeScheduleRegistrationRecord();
void FreeScheduleRegistrationRecord(Record *);
void FreeScheduleRegistrationRecord(Record *, Record *);

int BSScheduleGetMemoryRequirements() {
    LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)27, 0);
    g_numRecords = resource->data[59]->value;
    if (g_numRecords <= 0)
        g_numRecords = 148;
    return g_numRecords * sizeof(Record);
}

void BSInitSchedule() {
    g_AllRecords = (Record *)BSUtilGetMemory(BSScheduleGetMemoryRequirements(), 0);
    Record *record = g_AllRecords;
    for (int i = 0; i < g_numRecords - 1; ++i, ++record) {
        record->next = record + 1;
        record->prev = 0;
    }
    record->next = 0;
    g_FreeRecordList = g_AllRecords;
}

void BSEndSchedule() {
    g_AllRecords = 0;
    g_FreeRecordList = 0;
}

Record *GetFreeScheduleRegistrationRecord() {
    Record *record = g_FreeRecordList;
    if (!record)
        return 0;
    g_FreeRecordList = record->next;
    return record;
}

void FreeScheduleRegistrationRecord(Record *record) {
    record->next = g_FreeRecordList;
    record->prev = 0;
    g_FreeRecordList = record;
}

void FreeScheduleRegistrationRecord(Record *first, Record *last) {
    last->next = g_FreeRecordList;
    g_FreeRecordList = first;
}

BSSchedule::BSSchedule() {
    active = false;
}

void BSSchedule::Init(Check check, int limit, int period) {
    callback = check;
    maxPerUpdate = limit;
    interval = period;
    active = true;
    head = 0;
    count = 0;
    frame = 0;
}

void BSSchedule::Reset(Check check, int limit, int period) {
    callback = check;
    maxPerUpdate = limit;
    interval = period;
    active = true;
    head = 0;
    count = 0;
    frame = 0;
}

void BSSchedule::Shutdown() {
    active = false;
    if (head) {
        FreeScheduleRegistrationRecord(head, head->prev);
    }
    head = 0;
}

Record *BSSchedule::Register(BSObject *object, unsigned short event, bool once,
                             int a, int b, int c, int d, int e) {
    bool found = true;
    Record *record = GetRegistration(object);
    if (!record) {
        record = GetFreeScheduleRegistrationRecord();
        if (!record)
            return 0;
        found = false;
    }
    record->object = object;
    record->event = event;
    record->args[0] = a;
    record->args[1] = b;
    record->args[2] = c;
    record->args[3] = d;
    record->args[4] = e;
    record->identity = object->queueIdentity;
    record->once = once;
    if (!found) {
        record->next = head;
        if (head) {
            record->prev = head->prev;
            head->prev->next = record;
            head->prev = record;
        } else {
            head = record;
            record->next = record;
            record->prev = record;
        }
        ++count;
    }
    return record;
}

void BSSchedule::Unregister(Record *record) {
    if (count > 1) {
        record->prev->next = record->next;
        record->next->prev = record->prev;
        if (head == record)
            head = record->next;
    } else {
        head = 0;
    }
    FreeScheduleRegistrationRecord(record);
    --count;
}

void BSSchedule::Unregister(BSObject *object) {
    Record *record = GetRegistration(object);
    if (record)
        Unregister(record);
}

void BSSchedule::Update() {
    if (++frame != interval)
        return;
    frame = 0;
    if (!head)
        return;
    Record *record = head;
    int processed = 0;
    while (processed < count) {
        if (record->identity == record->object->queueIdentity) {
            if (++processed > maxPerUpdate) {
                head = record;
                return;
            }
            Record *current = record;
            record = record->next;
            int data;
            int delay = 0;
            if (callback(current->object, current->args[0], current->args[1], current->args[2],
                         current->args[3], current->args[4], &data, &delay)) {
                if (delay)
                    BSRegisterTimerEvent(delay, current->event, current->object, (void *)data, TIMER_KEEP_EARLIER);
                else
                    BSObjectTriggerEvent(current->object, current->event, (void *)data, 0, false);
                if (current->once)
                    Unregister(current);
            }
        } else {
            Record *stale = record;
            record = record->next;
            Unregister(stale);
        }
        if (!count)
            return;
    }
    head = record;
}

Record *BSSchedule::GetRegistration(const BSObject *object) const {
    Record *record = head;
    for (int i = 0; i < count; ++i) {
        if (record->object == object)
            return record;
        record = record->next;
    }
    return 0;
}
