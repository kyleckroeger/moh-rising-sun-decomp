// AI-assisted GR8E69 reconstruction. See docs/research/frontend-save-handlers.md.
#include "GameSettings.h"
#include "Objectives.h"
#include <stdio.h>
#include <string.h>

void EmitNumber(char *&dest, unsigned int value, bool pad) {
    // The observed callers pass timestamp fields. The largest is a 16-bit year.
    char text[8];
    if (!value) {
        if (pad) sprintf(text, "00");
        else sprintf(text, "0");
    } else if (pad) sprintf(text, "%02d", value);
    else sprintf(text, "%d", value);
    for (unsigned int i = 0; i < strlen(text); ++i)
        *dest++ = text[i];
}

extern char out[256] asm("out.3327");

char *ToString(const Timestamp &stamp) {
    const char *format = g_pPopUpMessageHandler->tables[0].GetString(1118);
    char *dest = out;
    for (; *format; ++format) {
        if (*format == '%') {
            ++format;
            if (*format == '%') {
                *dest++ = *format;
                continue;
            }
            bool pad = false;
            if (*format == '0') {
                pad = true;
                ++format;
            }
            switch (*format) {
            case 'y': EmitNumber(dest, stamp.year, pad); break;
            case 'd': EmitNumber(dest, stamp.day, pad); break;
            case 'H': EmitNumber(dest, stamp.hour, pad); break;
            case 'm': EmitNumber(dest, stamp.minute, pad); break;
            case 's': EmitNumber(dest, stamp.second, pad); break;
            case 'k': EmitNumber(dest, stamp.hour + 1, pad); break;
            case 'h': {
                unsigned int hour = stamp.hour + 1;
                if (hour > 12) hour -= 12;
                EmitNumber(dest, hour, pad);
                break;
            }
            case 'K': {
                unsigned int hour = stamp.hour;
                if (hour > 12) hour -= 12;
                if (hour == 0) hour = 12;
                EmitNumber(dest, hour, pad);
                break;
            }
            case 'M': {
                int index;
                switch (stamp.month) {
                case 1: index = 1121; break;
                case 2: index = 1122; break;
                case 3: index = 1123; break;
                case 4: index = 1124; break;
                case 5: index = 1125; break;
                case 6: index = 1126; break;
                case 7: index = 1127; break;
                case 8: index = 1128; break;
                case 9: index = 1129; break;
                case 10: index = 1130; break;
                case 11: index = 1131; break;
                case 12: index = 1132; break;
                default: index = 1115; break;
                }
                const char *month = g_pPopUpMessageHandler->tables[0].GetString(index);
                for (unsigned int i = 0; i < strlen(month); ++i)
                    *dest++ = month[i];
                break;
            }
            case 'a': {
                int index = stamp.hour > 11 ? 1120 : 1119;
                const char *period = g_pPopUpMessageHandler->tables[0].GetString(index);
                for (unsigned int i = 0; i < strlen(period); ++i)
                    *dest++ = period[i];
                break;
            }
            default: *dest++ = *format; break;
            }
        } else *dest++ = *format;
    }
    *dest = 0;
    return out;
}
