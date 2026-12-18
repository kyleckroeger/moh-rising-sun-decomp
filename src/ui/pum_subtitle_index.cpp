// AI-assisted reconstruction from GR8E69 pumhandler.cpp. See docs/Objectives.md.
#include "Objectives.h"
#include "StringCRC.h"

static inline int SkipSubtitle(unsigned int crc) {
    static unsigned int crcs[] = {
        GetStringCRC("Plane_Bullet_Impact"), GetStringCRC("tank_turret_move_lp")
    };
    static int numCrcs = sizeof(crcs) / sizeof(crcs[0]);
    for (int i = 0; i < numCrcs; ++i) {
        if (crc == crcs[i])
            return 1;
    }
    return 0;
}

int GetSubtitleIndexFromCRC(unsigned int crc) {
    if (SkipSubtitle(crc))
        return -1;
    return g_pPopUpMessageHandler->tables[1].GetIndexFromCRC(crc);
}
