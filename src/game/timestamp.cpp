// AI-assisted GR8E69 reconstruction. See docs/Memory.md.
#include "GameSettings.h"

// Dolphin's os.h uses variadic macros unsupported by this compiler.
struct OSCalendarTime {
    int sec, min, hour, mday, mon, year, wday, yday, msec, usec;
};
extern "C" long long OSGetTime();
extern "C" void OSTicksToCalendarTime(long long, OSCalendarTime *);

Timestamp Timestamp::Now() {
    OSCalendarTime calendar;
    OSTicksToCalendarTime(OSGetTime(), &calendar);
    Timestamp value;
    value.year = calendar.year;
    value.month = calendar.mon + 1;
    value.day = calendar.mday;
    value.hour = calendar.hour;
    value.minute = calendar.min;
    value.second = calendar.sec;
    return value;
}
